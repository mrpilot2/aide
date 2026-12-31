# The demo's Plugin SDK: what plugins for the demo are built with. The demo
# links it too, so both use the same Service headers.
aide_add_plugin_sdk(
  aide_demo_plugin_sdk
  NAMESPACE AideDemo::
  PACKAGE AideDemoPluginSdk
  APPLICATION_ID org.aide.demo
  HEADERS
    BASE_DIRS include
    FILES include/demo/demomenu.hpp include/demo/workspaceservice.hpp
)
