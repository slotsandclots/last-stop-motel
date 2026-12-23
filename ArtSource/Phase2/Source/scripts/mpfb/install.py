import bpy, addon_utils, sys
z = "/mnt/user-data/uploads/Last Stop Motel/Saved/ArtTransfer/mpfb/add-on-mpfb-v2.0.18.zip"
print(bpy.app.version_string)
print([r.module for r in bpy.context.preferences.extensions.repos])
r = bpy.ops.extensions.package_install_files(filepath=z, repo='user_default', enable_on_install=True)
print(r)
print(bpy.context.preferences.addons.keys())
bpy.ops.wm.save_userpref()
