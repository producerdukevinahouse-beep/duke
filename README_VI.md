# DUKE VST

Plugin nhạc cụ sample và xử lý âm thanh, giao diện Modern Dark / Neon Green.

## Tính năng trong mã nguồn hiện tại
- Nạp sample audio qua JUCE AudioFormatManager.
- Phát sample bằng MIDI, tối đa 32 voice.
- Pitch theo MIDI note, ADSR, Loop và Mono.
- Filter Low-pass / Band-pass / High-pass.
- 8 chế độ saturation/distortion: Tape, Tube, Transistor, Soft Clip, Hard Clip, Downsample, Bitcrush, Fuzz.
- Stereo width, LFO tremolo.
- Lưu tham số và khôi phục đường dẫn sample.

## Build Windows x64 VST3
Dự án dùng JUCE 8.0.6 qua CMake FetchContent. GitHub Actions chạy trên Windows Server 2022, có Visual Studio 2022 và MSVC sẵn. Máy cá nhân không cần cài Desktop development with C++.

Vào GitHub > Actions > Build DUKE VST3 (Windows x64) > Run workflow. Khi thành công, tải artifact Duke_VST3_Windows_x64.

## Trạng thái
Chỉ xác nhận binary khi GitHub Actions build thành công. Sau đó vẫn cần kiểm thử nạp plugin và phát MIDI trong FL Studio.
