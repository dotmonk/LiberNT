
include_directories(
    ${LIBERNT_SOURCE_DIR}/modules/rostests/apitests/include
    ${LIBERNT_SOURCE_DIR}/drivers/network/dd/rtw8852bs)

add_executable(rtw8852be_unittest HwKey.c Iqk.c PciBd.c Reorder.c TxAgg.c testlist.c)
set_module_type(rtw8852be_unittest win32cui)
add_importlibs(rtw8852be_unittest msvcrt kernel32 ntdll)
add_rostests_file(TARGET rtw8852be_unittest)
