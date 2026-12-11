
include_directories(
    ${REACTOS_SOURCE_DIR}/modules/rostests/apitests/include
    ${REACTOS_SOURCE_DIR}/drivers/usb/usbxhci)

add_executable(usbxhci_unittest XhciInterval.c testlist.c)
set_module_type(usbxhci_unittest win32cui)
add_importlibs(usbxhci_unittest msvcrt kernel32 ntdll)
add_rostests_file(TARGET usbxhci_unittest)
