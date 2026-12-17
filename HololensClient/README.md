# RMS-XR HoloLens client

Open this directory as a Unity project. The client displays the stereo reconstruction and exchanges gestures, virtual tool poses and camera frames with the [Linux server](../HololensServer/).

## Restore the project

1. Install Unity **2020.3.35f1** with Universal Windows Platform (UWP) build support, Visual Studio with UWP and C++ tools, a Windows SDK, and Python 3.8 or later. See [Microsoft's HoloLens build guide](https://learn.microsoft.com/en-us/windows/mixed-reality/develop/unity/build-and-deploy-to-hololens).
2. Close Unity and run this command from the directory containing this README.
   ```powershell
   py -3 restore.py
   ```
   The [restore script](restore.py) verifies SHA-256 hashes and installs the pinned MRTK 2.7.3 and Microsoft OpenXR 1.2.1 packages, QR 0.5.3037, VCRT Forwarders 1.0.5 and the camera plug-ins. It stops if a local file differs. Keep the checked-in plug-in metadata in place.
3. Open the project in Unity Hub. Let Package Manager finish, then choose **Window → TextMeshPro → Import TMP Essential Resources** to install the fonts and shaders from the pinned TextMeshPro package.
4. Open [Assets/Scenes/HololensClient.unity](Assets/Scenes/HololensClient.unity). Check that it is enabled in Build Settings. Apply the MRTK recommended project settings for HoloLens 2.

## Build and connect

- Select **Universal Windows Platform** and **ARM64** for HoloLens 2. Enable OpenXR for UWP and add `XR_PLUGIN_OPENXR` to the UWP scripting define symbols for camera coordinate conversion. Review the camera, network and spatial perception capabilities in Player Settings.
- Build the Visual Studio solution. Use your own signing identity and certificate when packaging. Follow [Microsoft's deployment instructions](https://learn.microsoft.com/en-us/windows/mixed-reality/develop/advanced-concepts/using-visual-studio?tabs=hl2) to deploy to the headset.
- Start the server on an isolated network. On the headset, enter the server's IPv4 address, dismiss the keyboard and select **Connect**. The app requests camera parameters before requesting frames. Allow device permissions as required. Check the reconstruction on the headset and the returned overlay on the workstation.

For Editor testing, the four components on the **Socket** object read their **Debug Ip** fields. They default to `127.0.0.1`. Set all four to the Linux host's address for a remote server. The Editor camera plug-in is a placeholder and can raise `NotImplementedException` in `CameraStreamHelper.Awake`. Validate camera capture on the headset.

The research protocol uses TCP ports 48002–48005 without encryption or authentication. Use only trusted participants and synthetic or de-identified inputs.
