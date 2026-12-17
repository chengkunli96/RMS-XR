<h1 align="center">Extended Reality with HMD-Assisted Guidance and Console 3D Overlay for Robotic Surgery Remote Mentoring</h1>

  <p align="center">
   RA-L 2024
    <br />
    <a href="https://chengkunli96.github.io/"><strong>Chengkun Li</strong></a>
    ·
    <a href="https://dblp.org/pid/239/9969.html"><strong>Yuqi Tong</strong></a>
    ·
    <a href="https://scholar.google.com/citations?user=HIjQdFQAAAAJ&hl=en"><strong>Yonghao Long</strong></a>
    ·
    <a href="https://scholar.google.com/citations?user=E4efwTgAAAAJ&hl=en"><strong>Weixin Si</strong></a>
    ·
    <a href="https://scholar.google.com/citations?user=PpzjA8UAAAAJ&hl=en"><strong>David Chun Man Yeung</strong></a>
    <br />
    ·
    <a href="https://www.med.cuhk.edu.hk/staff/dr-chan-ying-kuen-jason"><strong>Jason Ying-Kuen Chan</strong></a>
    ·
    <a href="http://www.cse.cuhk.edu.hk/~qdou/"><strong>Qi Dou</strong></a>
  </p>

  <p align="center">
    <a href="https://ieeexplore.ieee.org/document/10669229">Paper</a> ·
    <a href="https://chengkunli96.github.io/RMS-XR/">Project page</a> ·
    <a href="HololensServer/">Server</a> ·
    <a href="HololensClient/">HoloLens client</a>
  </p>

RMS-XR is the research implementation accompanying our [RA-L 2024 paper](https://ieeexplore.ieee.org/document/10669229). A remote mentor views a 3D reconstruction through an optical see-through headset and uses hand gestures to position virtual instruments. The console surgeon sees the guidance overlaid on the stereo views.

## Overview
![overview](docs/teaser.jpg)

**A** operates the robot at the console. **B** shares a local camera view with the other participants. **C** provides guidance remotely using virtual instruments.

## Code

The two components communicate over TCP. The Linux server estimates disparity from a stereo image pair and sends color and depth information to the headset. The HoloLens 2 client renders a point cloud and returns tool poses and annotations for the console overlay.

| Component | Requirements | Start here |
| --- | --- | --- |
| [Server](HololensServer/) | Linux, NVIDIA GPU, CUDA, TensorRT 8, OpenCV with viz, evpp | [Build and run with rectified image pairs](HololensServer/README.md) |
| [Client](HololensClient/) | Unity 2020.3.35f1, Windows UWP tools, HoloLens 2 | [Restore packages and deploy](HololensClient/README.md) |

```sh
git clone https://github.com/chengkunli96/RMS-XR.git
cd RMS-XR
```

Start the server with a calibrated stereo sequence, then connect the headset to the server's LAN address. The setup guides include scripts for fetching the model and client dependencies. Recordings, credentials and device signing certificates are excluded.

**Research prototype.** This software has not been validated for clinical use. Use synthetic or de-identified inputs on a trusted, isolated network. The prototype transmits video and tracking data without authentication or encryption.

## License

RMS-XR source code is licensed under [Apache 2.0](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for components with separate terms. Previously published MIT materials retain their [original notice](licenses/Previous-MIT.txt).

## 📝 Citation

If you use RMS-XR in your research, please cite the paper.

```bibtex
@article{li2024extended,
  title={Extended reality with HMD-assisted guidance and console 3d overlay for robotic surgery remote mentoring},
  author={Li, Chengkun and Tong, Yuqi and Long, Yonghao and Si, Weixin and Yeung, David Chun Man and Chan, Jason Ying-Kuen and Dou, Qi},
  journal={IEEE Robotics and Automation Letters},
  year={2024},
  publisher={IEEE}
}
```

## 🙋‍♀️ Feedback and Contact
For questions, contact [Chengkun Li](mailto:chengkunli@link.cuhk.edu.hk) or [Med-AIR](https://github.com/med-air).
