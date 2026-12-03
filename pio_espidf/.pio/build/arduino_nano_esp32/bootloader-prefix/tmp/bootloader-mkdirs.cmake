# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/A/.platformio/packages/framework-espidf/components/bootloader/subproject")
  file(MAKE_DIRECTORY "C:/Users/A/.platformio/packages/framework-espidf/components/bootloader/subproject")
endif()
file(MAKE_DIRECTORY
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader"
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix"
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/tmp"
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/src/bootloader-stamp"
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/src"
  "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/A/Documents/Arduino/DigiFrame/pio_espidf/.pio/build/arduino_nano_esp32/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
