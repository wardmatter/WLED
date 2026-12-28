# CoreMatrix 本地测试版

基于 [WLED 主线 8993580](https://github.com/wled/WLED/commit/89935805143e073e5f85a3d02e934c276517281b)，版本 17.0.0-devV5。仅适用于 [CoreMatrix C158](https://docs.m5stack.com/en/core/CoreMatrix) 的 ESP32-C61HR8、16 MB Flash 和 8 MB PSRAM。开发板定义借用 C61 的 QIO 和四线 PSRAM 参数，Flash 大小和分区按 CoreMatrix 设置。

## 连接 Music Assistant

1. 让 WLED 和 Music Assistant 处于允许 UDP 组播的同一局域网。在 WLED 的 Config → Usermods → AudioReactive 中确认启用，Sync 模式为 Receive，端口为 11988。新配置已预设这些值。
2. 在 Music Assistant 2.11.3 中添加 [WLED Audio Sync](https://github.com/music-assistant/server/tree/2.11.3/music_assistant/providers/wled_audio_sync) 插件，用同一端口建立同步区。将同步区的虚拟播放器与实际音箱编组，再播放音乐。该插件处于 beta 阶段，依赖 MA 端的 Sendspin。板端只接收 [Audio Sync v2](https://github.com/music-assistant/server/blob/2.11.3/music_assistant/providers/wled_audio_sync/packet.py) 组播。
3. 在 WLED 选择 GEQ，将频段数设为最大。也可以在本目录执行下方命令，替换设备地址。它只改变当前显示，不覆盖已保存的预设。
4. 查看 WLED Info。Audio Source 显示 “UDP sound sync - receiving” 且 UDP Sound Sync 显示 v2，才说明当前收到音频数据。若为 idle，先核对编组、端口和网络对 239.0.0.1 的转发。若始终满屏，调低插件的 Sensitivity。灯效落后于音乐时可调高 Light timing。

```sh
curl -f -H 'Content-Type: application/json' --data-binary @geq.json http://wled.local/json/state
```

## 硬件范围

固件固定为单块 16×16 面板，行优先、左上起点。不要通过 LED Preferences 改接外部灯带或调整 I²C 引脚。GPIO 0 和 1 分别接 SDA 和 SCL。参照 [M5GFX 驱动](https://github.com/m5stack/M5GFX/blob/master/src/lgfx/v1/panel/Panel_TM1680.inl) 打包每帧 32 字节。每个白光像素只支持开关，以 RGB 最亮通道做空间抖动，全屏由 TM1680 的 16 档 PWM 调光。实机检查应包括四角位置、断电重启、关灯和低亮度。板载按键、蜂鸣器和 IMU 未接入。

## 本地构建

从仓库根目录执行。使用 pioarduino Core 6.2.1。首次构建需生成 C61 的 ESP-IDF 库，所需时间较长。

```sh
npm ci
npm run build
pio run -e corematrix
c++ -std=c++17 tools/corematrix/test_frame.cpp -o /tmp/cm-frame && /tmp/cm-frame
c++ -std=c++17 tools/corematrix/test_bus.cpp -o /tmp/cm-bus && /tmp/cm-bus
```

串口首次安装与 WLED OTA 所需镜像不同。首次安装会覆盖现有固件，务必先备份。仅当已有相同分区布局的 CoreMatrix WLED 时才使用应用镜像 OTA。
