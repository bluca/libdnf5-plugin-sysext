// SPDX-License-Identifier: LGPL-2.1-or-later

#include "extension_guard.hpp"

#include <libdnf5/base/base.hpp>
#include <libdnf5/plugin/iplugin.hpp>
#include <unistd.h>

#include <cstring>
#include <optional>

using namespace libdnf5;

namespace {

constexpr const char * PLUGIN_NAME = "systemd-sysext";
constexpr plugin::Version PLUGIN_VERSION{.major = 1, .minor = 0, .micro = 0};
constexpr PluginAPIVersion REQUIRED_PLUGIN_API_VERSION{.major = 2, .minor = 0};
constexpr const char * ATTRIBUTES[]{"description", nullptr};

class SystemdSysext final : public plugin::IPlugin {
public:
    using IPlugin::IPlugin;

    PluginAPIVersion get_api_version() const noexcept override { return REQUIRED_PLUGIN_API_VERSION; }
    const char * get_name() const noexcept override { return PLUGIN_NAME; }
    plugin::Version get_version() const noexcept override { return PLUGIN_VERSION; }
    const char * const * get_attributes() const noexcept override { return ATTRIBUTES; }
    const char * get_attribute(const char * name) const noexcept override {
        return std::strcmp(name, "description") == 0 ? "Unmerge system and configuration extensions during DNF operations."
                                                      : nullptr;
    }

    void pre_base_setup() override {
        if (!guard && geteuid() == 0 && get_base().get_config().get_installroot_option().get_value() == "/") {
            guard.emplace("/run");
        }
    }

    void finish() noexcept override { guard.reset(); }

private:
    std::optional<dnf5_sysext::ExtensionGuard> guard;
};

thread_local std::exception_ptr last_exception;

}  // namespace

PluginAPIVersion libdnf_plugin_get_api_version() {
    return REQUIRED_PLUGIN_API_VERSION;
}

const char * libdnf_plugin_get_name() {
    return PLUGIN_NAME;
}

plugin::Version libdnf_plugin_get_version() {
    return PLUGIN_VERSION;
}

plugin::IPlugin * libdnf_plugin_new_instance(LibraryVersion, plugin::IPluginData & data, ConfigParser &) try {
    return new SystemdSysext(data);
} catch (...) {
    last_exception = std::current_exception();
    return nullptr;
}

void libdnf_plugin_delete_instance(plugin::IPlugin * instance) {
    delete instance;
}

std::exception_ptr * libdnf_plugin_get_last_exception() {
    return &last_exception;
}
