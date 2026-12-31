# Linux's graphics drivers on LinuxKPI. PureDarwin's projects find the layer by relative paths, so build.sh copies them
# next to it.
foreach(kext PDDRM PDDRMDri PDDRMi915 PDDRMamdgpu PDDRMradeon PDDRMnouveau)
    add_subdirectory(/build/src/Extensions/Graphics/${kext} ${kext})
endforeach()
add_subdirectory(virtio)
add_subdirectory(firmware)
