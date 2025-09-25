{
  "targets": [
    {
      "target_name": "electron_os_integration",
      "sources": [
        "src/addon.cc",
        "src/power/bindings/power_module.cc",
        "src/storage/bindings/storage_module.cc",
        "src/sensors/bindings/sensors_module.cc",
        "src/notifications/bindings/notifications_module.cc",
        "src/display/bindings/display_module.cc",
        "src/audio/bindings/audio_module.cc"
      ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")"
      ],
      "dependencies": [
        "<!(node -p \"require('node-addon-api').gyp\")"
      ],
      "cflags!": [ "-fno-exceptions" ],
      "cflags_cc!": [ "-fno-exceptions" ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ],

      "conditions": [
        ['OS=="win"', {
          "sources": [
            "src/power/bindings/win.cc",
            "src/storage/bindings/win.cc",
            "src/sensors/bindings/win.cc",
            "src/notifications/bindings/win.cc",
            "src/display/bindings/win.cc",
            "src/audio/bindings/win.cc"
          ],
          "msvs_settings": {
            "VCCLCompilerTool": {
              "ExceptionHandling": 1, # /EHsc
              "AdditionalOptions": [ "/std:c++17" ]
            }
          },
          "link_settings": {
            "libraries": [
              "-lPowrProf.lib",
              "-lSetupAPI.lib",
              "-lSensorsapi.lib",
              "-lPropsys.lib",
              "-lDxgi.lib",
              "-lDxva2.lib",
              "-lOle32.lib",
              "-lWindowsApp.lib"
            ]
          }
        }],
        ['OS=="mac"', {
          "sources": [
            "src/power/bindings/mac.mm",
            "src/storage/bindings/mac.mm",
            "src/sensors/bindings/mac.mm",
            "src/notifications/bindings/mac.mm",
            "src/display/bindings/mac.mm",
            "src/audio/bindings/mac.mm"
          ],
          "xcode_settings": {
            "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
            "CLANG_CXX_LIBRARY": "libc++",
            "MACOSX_DEPLOYMENT_TARGET": "10.15", # Necessário para UserNotifications e HDR
            "OTHER_LDFLAGS": [
              "-framework Foundation",
              "-framework IOKit",
              "-framework CoreServices",
              "-framework AppKit",
              "-framework CoreGraphics",
              "-framework UserNotifications",
              "-framework CoreAudio",
              "-framework AudioToolbox"
            ]
          }
        }],
        ['OS=="linux"', {
          "sources": [
            "src/power/bindings/linux.cc",
            "src/storage/bindings/linux.cc"
            # Note: Nenhum arquivo nativo para os outros módulos no Linux
          ],
          "link_settings": {
            "libraries": [
              "-lupower-glib",
              "-lgio-2.0",
              "-lgobject-2.0",
              "-lglib-2.0"
            ]
          }
        }]
      ]
    }
  ]
}
