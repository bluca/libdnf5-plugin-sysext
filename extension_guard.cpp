// SPDX-License-Identifier: LGPL-2.1-or-later

#include "extension_guard.hpp"

#include <fcntl.h>
#include <systemd/sd-varlink.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <system_error>

namespace dnf5_sysext {

namespace {

constexpr const char * UNMERGE = "io.systemd.sysext.Unmerge";
constexpr const char * REFRESH = "io.systemd.sysext.Refresh";

// Separate open file descriptions represent separate Bases, even within one daemon process.
// Byte 0 serializes transitions; each live Base holds a shared lock on byte 1.
constexpr off_t TRANSITION = 0;
constexpr off_t USERS = 1;

bool set_lock(int fd, off_t byte, short type, bool wait = true) {
    struct flock range{};
    range.l_type = type;
    range.l_whence = SEEK_SET;
    range.l_start = byte;
    range.l_len = 1;
    while (fcntl(fd, wait ? F_OFD_SETLKW : F_OFD_SETLK, &range) < 0) {
        const int error = errno;
        if (error == EINTR) {
            continue;
        }
        if (!wait && (error == EACCES || error == EAGAIN)) {
            return false;
        }
        throw std::system_error(error, std::generic_category(), "systemd-sysext: locking extension state");
    }
    return true;
}

}  // namespace

ExtensionGuard::LockFile::LockFile(const std::filesystem::path & path)
    : fd(open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600)) {
    if (fd < 0) {
        throw std::system_error(errno, std::generic_category(), path.string());
    }
}

ExtensionGuard::LockFile::~LockFile() {
    close(fd);
}

void ExtensionGuard::call(const char * method, const char * image_class) const {
    sd_varlink * link{};
    int rc = sd_varlink_connect_address(&link, socket_path.c_str());
    if (rc < 0) {
        throw std::system_error(-rc, std::generic_category(), socket_path.string());
    }
    std::unique_ptr<sd_varlink, decltype(&sd_varlink_unref)> connection{link, sd_varlink_unref};
    // Image dissection and unit reloads can take longer than the default Varlink timeout.
    rc = sd_varlink_set_relative_timeout(link, UINT64_MAX);
    if (rc < 0) {
        throw std::system_error(-rc, std::generic_category(), "setting sysext Varlink timeout");
    }
    const char * error{};
    sd_json_variant * reply{};
    rc = sd_varlink_callbo(link, method, &reply, &error, SD_JSON_BUILD_PAIR_STRING("class", image_class));
    if (rc < 0 || error) {
        std::string context = std::string(method) + "(" + image_class + ")";
        if (error) {
            context += ": ";
            context += error;
            rc = sd_varlink_error_to_errno(error, reply);
        }
        throw std::system_error(-rc, std::generic_category(), context);
    }
}

void ExtensionGuard::refresh() const noexcept {
    for (const char * image_class : {"confext", "sysext"}) {
        try {
            call(REFRESH, image_class);
        } catch (const std::exception & ex) {
            // Base's logger is already destroyed when plugins are finalized.
            std::fprintf(stderr, "systemd-sysext: failed to refresh %s: %s\n", image_class, ex.what());
        }
    }
}

ExtensionGuard::ExtensionGuard(const std::filesystem::path & runtime_dir)
    : socket_path(runtime_dir / "systemd/io.systemd.sysext"), lock(runtime_dir / "dnf5-systemd-sysext.lock") {
    set_lock(lock.fd, TRANSITION, F_WRLCK);
    const bool first = set_lock(lock.fd, USERS, F_WRLCK, false);
    set_lock(lock.fd, USERS, F_RDLCK);
    try {
        if (first) {
            call(UNMERGE, "sysext");
            call(UNMERGE, "confext");
        }
        set_lock(lock.fd, TRANSITION, F_UNLCK);
    } catch (const std::exception &) {
        if (first) {
            refresh();
        }
        throw;
    }
}

ExtensionGuard::~ExtensionGuard() {
    try {
        set_lock(lock.fd, TRANSITION, F_WRLCK);
        if (set_lock(lock.fd, USERS, F_WRLCK, false)) {
            refresh();
        }
        // Closing the fd releases both locks together, after restoration.
    } catch (const std::system_error & ex) {
        std::fprintf(stderr, "systemd-sysext: cannot finalize extension state: %s\n", ex.what());
    }
}

}  // namespace dnf5_sysext
