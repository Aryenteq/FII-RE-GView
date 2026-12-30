# GView PNG plugin: setup

Our code is in `Types/PNG`, plus one line in the main `CMakeLists.txt`. Fork: https://github.com/Aryenteq/FII-RE-GView

## 1. Prepare your system

**Bazzite** (or any other immutable distro): build inside an Ubuntu container, not on the host.

```bash
distrobox create --name gview --image docker.io/library/ubuntu:24.04
distrobox enter gview
```

Run everything below inside the container. Your files are shared with the host, so you can edit them in your usual editor.

**Ubuntu 24.04, or the container above:**

```bash
sudo apt update
sudo apt install build-essential cmake git curl zip unzip tar python3 python3-venv \
  ninja-build pkg-config libsdl2-dev libsdl2-ttf-dev libltdl-dev \
  autoconf autoconf-archive automake libtool gdb
```

`python3-venv` is missing from GView's docs, but the build fails without it.

**Windows:** install CMake and Visual Studio with "Desktop development with C++". After step 2, open `build\GView.sln`, not the whole folder. See the [course guide](https://rzaharia.github.io/FiiReverseEngineering/projects/how-to-use-gview.html).

## 2. Get the code and build

```bash
git clone --recurse-submodules https://github.com/Aryenteq/FII-RE-GView.git GView
cd GView
cmake -B build
cmake --build build -j8
```

- The first build is slow because it compiles all the dependencies. Later builds only compile what changed.
- If you run out of RAM, use `-j4`.
- If you cloned without submodules: `git submodule update --init --recursive`

## 3. Run

You always start GView from a terminal, and give it the path of the file to open.

**1.** On Bazzite, enter the container first (skip this on Ubuntu):

```bash
distrobox enter gview
```

**2.** Go to the folder with the compiled program. The path starts from wherever you cloned GView:

```bash
cd GView/bin/Debug
```

**3.** Only once, after the first build, register the plugin:

```bash
./GView reset
```

**4.** Open one of the test images, or any other PNG:

```bash
./GView open ../../test/rgb_text.png
./GView open ~/Pictures/photo.png
```

If the path has spaces, put it in quotes: `"/path/to/my photo.png"`

**5.** Check that the window title says `PNG`, then press **Alt+I** for the Information panel and **Alt+C** for the Chunks panel.

### Test images

They are in the `test` folder, next to this guide.

| File | What it is | What you should see |
|---|---|---|
| `rgba.png` | normal image with transparency | 128 x 128, RGB + Alpha, 5 chunks |
| `rgb_text.png` | small image with a text comment | 64 x 48, RGB, 4 chunks |
| `bad_crc.png` | `rgb_text.png` with one byte changed | `tEXt` has an invalid CRC, in the Chunks panel |
| `trailing_data.png` | text hidden after the end of the image | red `Extra data` at the end |
| `truncated.png` | file cut before the end | red `Bad chunk` |
| `huge_length.png` | chunk that claims to be about 4 GB | red `Bad chunk` |
| `no_ihdr.png` | image header missing | "Missing or invalid IHDR chunk" in the panel |
| `signature_only.png` | only the first 8 bytes of a PNG | 0 chunks, and the same IHDR error |

The last six are broken or unusual on purpose. GView must open all of them without crashing.

## Shortcuts for testing

| Key | What it does |
|---|---|
| **Alt+I** | Open our Information panel |
| **Alt+C** | Open our Chunks panel, with the CRC status of each chunk |
| **Enter** / **F9** | In the Chunks panel: go to the chunk / select the whole chunk |
| **Esc** | Go back to the viewer. In the viewer, close the file. With no file open, exit GView |
| **F6** | Change the number of columns, which also shows the hex values |
| **F5** or **Ctrl+G** | Go to an offset |
| **Ctrl+F** | Find text or bytes, for example `IDAT` |
| **Ctrl+Home** / **Ctrl+End** | Start / end of the file |
| **Ctrl+PageUp** / **Ctrl+PageDown** | Start / end of the current chunk. Press **Right** at the end to enter the next chunk |
| **F4** | Switch viewer (we only have the Buffer View for now) |
| **F1** | List of all the shortcuts |

The chunk name is in the `Name` column on the left, and in the bar at the bottom for the cursor position.

**Quick test:** open `rgb_text.png` -> title says `PNG` -> `Alt+I` shows 64 x 48 -> `Esc` -> `F6` shows the hex -> `Ctrl+F`, type `IDAT`, Enter -> the `IDAT` text is selected.

**See the last chunk:** jumping with `Ctrl+End` can leave the chunk name empty. That comes from GView, not from our plugin. Press **F6** and it appears, or walk there from the start with `Ctrl+PageDown`, `Right`, `Ctrl+PageDown`, `Right`...

## After changing code

From the `GView` folder:

```bash
cmake --build build -j8                 # everything
cmake --build build --target PNG -j8    # only our plugin
```

Close and reopen GView to load the new version.

## Common problems

| Problem | Fix |
|---|---|
| Title says `GENERIC` instead of `PNG` | Run `./GView reset`. If it still does, check that `bin/Debug/Types/libPNG.tpl` exists and that the file really is a PNG |
| Changed `Pattern`, `Priority` or `Description` in `UpdateSettings` | Run `./GView reset` again |
| `GView updateConfig` does nothing useful | It is in the help text but not implemented. Use `reset` |
| Build fails at `libsystemd` | Install `python3-venv`, then run `cmake -B build` again |
| `cmake` or `g++` not found on Bazzite | You are on the host. Run `distrobox enter gview` first |
| Added a new `.cpp` file, but it is not compiled | Add it to `Types/PNG/src/CMakeLists.txt` |
| Missing DLLs on Windows | Copy the files from `build\vcpkg_installed\x64-windows\bin` to `bin\Debug` |

`reset` also puts all your GView settings back to default.

## Watch out for

- **Do not decode images with `img.Create(buffer)` like `Types/JPG` does.** GView's PNG loader seems to read out of bounds for images that are not RGBA. Use `libpng` directly and request RGBA.
- **GView also has a browser (WebAssembly) build without `libpng`.** Code that uses `libpng` must not break it.
- **PNG integers are big endian.** Convert them with `Endian::BigToNative`.
- **Never trust sizes read from the file.** Test with truncated and corrupted PNGs too.

## Useful links

- [Type plugin tutorial](https://youtu.be/Rgbqzl69efg) (recorded on an older GView version)
- [PNG specification](https://www.w3.org/TR/png-3/)
- [Project list](https://rzaharia.github.io/FiiReverseEngineering/projects/project-list.html)
