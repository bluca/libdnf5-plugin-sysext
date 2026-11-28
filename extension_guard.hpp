// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef LIBDNF5_PLUGIN_SYSTEMD_SYSEXT_EXTENSION_GUARD_HPP
#define LIBDNF5_PLUGIN_SYSTEMD_SYSEXT_EXTENSION_GUARD_HPP

#include <filesystem>

namespace dnf5_sysext {

class ExtensionGuard {
public:
    explicit ExtensionGuard(const std::filesystem::path & runtime_dir);
    ~ExtensionGuard();

    ExtensionGuard(const ExtensionGuard &) = delete;
    ExtensionGuard & operator=(const ExtensionGuard &) = delete;

private:
    struct LockFile {
        explicit LockFile(const std::filesystem::path & path);
        ~LockFile();

        int fd;
    };

    void call(const char * method, const char * image_class) const;
    void refresh() const noexcept;

    const std::filesystem::path socket_path;
    LockFile lock;
};

}  // namespace dnf5_sysext

#endif
