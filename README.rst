..
    SPDX-License-Identifier: LGPL-2.1-or-later

########################
Systemd Extension Plugin
########################

When ``systemd-sysext`` and/or ``systemd-confext`` are in use, ``/usr`` (and
``/opt``), and ``/etc`` are read-only, meaning ``dnf`` write operations will
fail. The ``systemd-sysext`` libdnf5 plugin lets privileged host operations
write to the base system when system extensions cover ``/usr`` or ``/opt``, or
configuration extensions cover ``/etc`` by calling ``systemd-sysext`` via the
``/run/systemd/io.systemd.sysext`` Varlink socket to unmerge extensions at the
beginning of the ``dnf`` command, and merge them again at the end.

Build and install
=================

Building requires CMake 3.24 or newer, a C++20 compiler, pkg-config, and
development files for libdnf5 and libsystemd (version 257 or newer). Python 3
is used only by the tests.

On a system with DNF5 installed under ``/usr``::

    cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_SYSCONFDIR=/etc
    cmake --build build
    ctest --test-dir build --output-on-failure

The tests use a temporary local Varlink socket.

Configuration
=============

The plugin is disabled by default. On a host with ``systemd-sysext.socket``
running, set ``enabled = host-only`` in
``/etc/dnf/libdnf5-plugins/00-systemd-sysext.conf`` to enable it. The plugin
skips non-root processes and alternate installroots.
Use it only where the socket manages the same host hierarchies that DNF sees.

Lifetime and recovery
=====================

Before base setup, the first participating libdnf5 Base calls ``Unmerge`` for
sysext and then confext. If either call fails, setup fails and the plugin
attempts to restore both classes. On teardown of the last participating Base,
it calls ``Refresh`` for confext and then sysext.

In ``dnf5daemon-server`` the scope is the whole D-Bus **session** rather than
each single request. This means that even a read-only client could keep
extensions unmerged by keeping its session open.
