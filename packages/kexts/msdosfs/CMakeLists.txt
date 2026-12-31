set(source ${UPSTREAM}/msdosfs)

# macOS loads it when something is mounted, which takes a daemon that Canopy doesn't have. This starts it once the
# kernel is ready for filesystems instead.
file(READ ${source}/Info-msdosfs_kext.plist plist)
string(REPLACE "$(PRODUCT_BUNDLE_IDENTIFIER)" com.apple.filesystems.msdosfs plist "${plist}")
string(REPLACE "$(MSDOSFS_VERSION)" 1.10 plist "${plist}")
string(REPLACE "<key>IOKitPersonalities</key>\n\t<dict/>" "<key>IOKitPersonalities</key>
	<dict>
		<key>msdosfs</key>
		<dict>
			<key>CFBundleIdentifier</key>
			<string>com.apple.filesystems.msdosfs</string>
			<key>IOClass</key>
			<string>IOService</string>
			<key>IOMatchCategory</key>
			<string>msdosfs</string>
			<key>IOProviderClass</key>
			<string>IOResources</string>
			<key>IOResourceMatch</key>
			<string>IOBSD</string>
		</dict>
	</dict>" plist "${plist}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Info.plist "${plist}")

add_kext_bundle(msdosfs KERNEL_PRIVATE INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    BUNDLE_IDENTIFIER com.apple.filesystems.msdosfs BUNDLE_VERSION 1.10
    MAIN_FUNCTION msdosfs_module_start ANTIMAIN_FUNCTION msdosfs_module_stop)
file(GLOB sources ${source}/msdosfs.kextproj/msdosfs.kmodproj/*.c)
target_sources(msdosfs PRIVATE ${sources})
target_compile_definitions(msdosfs PRIVATE DEBUG=0)
install(TARGETS msdosfs DESTINATION System/Library/Extensions)
