# Download page

Static download page deployed to Vercel: https://replayer-site.vercel.app

The disk image is deliberately not in git. To publish a new build:

```bash
# 1. Build and bundle a self-contained app
cmake --build build
macdeployqt6 build/RePlayer.app -libpath="<qt-and-mpv-lib-dir>"

# 2. Package it
hdiutil create -volname RePlayer -srcfolder <staging> -ov -format UDZO \
    web/RePlayer-macos.dmg

# 3. Deploy
cd web && vercel deploy --prod
```

Keep the version string in `index.html` in step with the tag you are shipping.
