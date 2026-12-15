# aetherdeps.cmake -- what aether-platformer needs from Aether.
#
# Aether reads this file at a fixed point of its configure step (the engine is
# added with add_subdirectory() from CMakeLists.txt, and it looks for
# aetherdeps.cmake in the top-level project directory). Every game executable
# built by this repo links exactly the plugins listed here.
#
# `platformer` is the framework every game is built on: the ECS components and
# systems, the entity factory and the room/world helpers under
# module/aether/src/aether/plugin/platformer. It brings secs and hadron with it
# (as libraries and include paths), which is why this repo no longer carries its
# own copies of those modules.
#
# `fpscam` is the debug free-fly camera. It is an opt-in plugin in Aether: each
# game installs it from its application's Ready() with
# aether::fpscamera::InstallDebugFPSCamera(), and the gameplay screens toggle the
# "debugfpscam" feature it registers on N1.
#
# Transitive plugin dependencies resolve automatically, so list only what the
# games include directly. An unknown name is a hard configure error listing the
# available plugins (see module/aether/src/aether/plugin/).
set(AETHER_PLUGINS
    platformer
    fpscam
)
