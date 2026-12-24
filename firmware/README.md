# Firmware (`STM32F103C8T6`)

Mã nguồn firmware bare-metal phân lớp cho **Energy Storage with Solar Tracker System** (`EE3003 – Lớp L01 – Nhóm 7`), triển khai trong **[Solar_Tracker_CubeMX/](Solar_Tracker_CubeMX/)** theo nguyên lý **High Cohesion – Loose Coupling** (*Chapter 2 & Chapter 12*) và bám sát cả 3 lưu đồ đặc tả.

---

## 1. Kiến trúc Module (`Core/Inc` & `Core/Src`)

| Lớp | File | Chức năng chính |
| :--- | :--- | :--- |
| **Config** | `app_config.h` | Gom tập trung toàn bộ chân GPIO/ADC/PWM, thông số cân chỉnh cơ khí, ngưỡng Deadband, chu kỳ lập lịch & I2C OLED. |
| **Driver** | `button_driver.{h,c}` | Chống rung không chặn (`20 ms`) cho 2 nút **`PB1` (`MODE`)** và **`PB8` (`PARK 90°`)**. |
| **Driver** | `oled_ssd1306.{h,c}` | Driver `SSD1306 128×64` (`1024 B` buffer tĩnh), tự gỡ kẹt bus `I2C1` (9 xung SCL + STOP), tự dò `0x78 / 0x7A`, tự hạ `400 kHz → 100 kHz` nếu nhiễu, định dạng số nguyên dấu phẩy tĩnh (không cần `_printf_float`). |
| **Driver** | `servo_pwm.{h,c}` | `TIM1 CH1/CH2` (`PA8/PA9`) `PWM 50 Hz`, kẹp góc `Pan [0°..180°]` & `Tilt [0°..90°]`, hỗ trợ quay mượt từng bước `Servo_StepTowardHome()`. |
| **App 1** | `sensor_processing.{h,c}` | Đọc `ADC1` 7 kênh (`71.5 cycles`, lọc trung bình 4 mẫu) + hiệu chuẩn bù `Offset[1..4]` 4 LDR lúc khởi động. |
| **App 2** | `sun_tracking.{h,c}` | Bám sáng 2 trục `dH = (TL+BL)-(TR+BR)`, `dV = (TL+TR)-(BL+BR)`, vùng chết `tol = 50`, bám mượt `1° / 18–28 ms` không khựng OLED, tự ngắt Relay sau `3 s` ổn định. |
| **App 4** | `battery_monitor.{h,c}` | Đo áp `mV` nguyên + lọc EMA cho Solar (`PA4`, `11:1`), pin nuôi `2× 18650` (`PA5`, `2:1`) và pin sạc đầu ra `4× 18650` (`PA6`, `2:1`); quy đổi `%pin` theo dải `3.7V – 4.2V`. |
| **App 5** | `power_manager.{h,c}` | Điều khiển `Relay PB0` (chờ nạp tụ `100 ms`), **RTC nội LSI `40 kHz` Alarm `30 phút` (`EXTI17`) + STM32 `Stop Mode`**, đánh thức tức thì bằng `PB1`/`PB8` (`EXTI1`/`EXTI8`) và khôi phục Clock `72 MHz`. |
| **App 6** | `system_control.{h,c}` | Vòng lặp điều khiển chính `100 ms` (làm mới OLED/LED `500 ms`), homed mượt lúc khởi động và điều phối 4 chế độ. |

---

## 2. Giao diện 4 Màn hình OLED & 2 Nút nhấn

* **Nút `PARK` (`PB8`):** Vào/thoát **`PARK`** — quay mượt `1° / 20 ms` về tư thế phẳng song song mặt đế (**`Pan = 90°`, `Tilt = 45°`**), giữ `1 s` rồi tự ngắt Relay tiết kiệm pin. Màn hình chỉ hiển thị **`PARK`** cỡ lớn và góc `PAN / TILT`.
* **Nút `MODE` (`PB1`):** Chuyển vòng 3 màn hình full-frame:
  1. **`AUTO`:** Bám sáng 2 trục tự động (`PAN`, `TILT`, `dH`, `dV`, `LDR`, `RLY`, `SOLAR`).
  2. **`PIN NGUON & PIN SAC`:** Hiển thị `%`, điện áp và thanh tiến trình cho cả khối `2× 18650` và `4× 18650` (hệ thống vẫn bám sáng bình thường ở nền).
  3. **`SLEEP`:** Ngắt Relay, hiển thị `%pin` 2 khối và đưa `STM32` vào `Stop Mode` (tự thức mỗi `30 phút` qua RTC Alarm).

---

## 3. Thông số Cân chỉnh & Kết quả Biên dịch (Đã kiểm chứng)

| Hạng mục | Giá trị |
| :--- | :--- |
| **Mốc cân chỉnh cơ khí** | `Pan 90° = 1950 µs` (`0°–180°`) \| `Tilt 45° = 1950 µs` (`0°–90°`, dải `1500–2400 µs`, nằm phẳng song song đế khi `PARK`) |
| **Chiều quay đã kiểm chứng** | `PAN_DIR_SIGN = -1`, `TILT_DIR_SIGN = -1` |
| **Vùng chết / Trễ ngắt Relay** | `LDR_DEADBAND_TOL = 50`, `DEADBAND_CUTOFF_MS = 3000 ms`, bước mượt `1° / 18 ms` (lệch lớn) & `1° / 28 ms` (gần tâm) |
| **Biên dịch (`arm-none-eabi-gcc -Wall`)** | **`0 errors, 0 warnings`** |
| **Bộ nhớ Flash / RAM** | **`FLASH: 29,312 B / 64 KB (44.73%)`** \| **`RAM: 3,368 B / 20 KB (16.45%)`** |
| **File nạp sẵn (`.hex`)** | [`Solar_Tracker_CubeMX/Solar_Tracker_CubeMX.hex`](Solar_Tracker_CubeMX/Solar_Tracker_CubeMX.hex) (`82,517 B`) |

---

## 4. Hướng dẫn Build & Nạp Firmware

### Build bằng CMake + Ninja (`STM32CubeCLT`)
```powershell
cmake -S firmware/Solar_Tracker_CubeMX -B firmware/Solar_Tracker_CubeMX/build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
cmake --build firmware/Solar_Tracker_CubeMX/build
```

### Nạp qua ST-Link V2 (`STM32_Programmer_CLI`)
```powershell
STM32_Programmer_CLI.exe -c port=SWD mode=UR reset=HWrst -w firmware/Solar_Tracker_CubeMX/Solar_Tracker_CubeMX.hex -v -rst
```
*(Hoặc mở thư mục `firmware/Solar_Tracker_CubeMX` trong **STM32CubeIDE** → nhấn **`F5` Refresh** → **Build** → **Run**; cấu hình `Debug.launch` đã bật sẵn `startServer = true`, `low_power_debug = enable` và `connect_under_reset`.)*

## Trạng thái
- [x] Đặc tả giao diện phần mềm & giải thuật bám sáng 2 trục (Chương 2, mục 4)
- [x] Mã nguồn firmware phân lớp hoàn chỉnh (`Core/Src`, `Core/Inc`, `.ioc`, `.hex`) & kiểm thử thực tế trên `STM32F103C8T6`
- [ ] Tài liệu thiết kế phần mềm chi tiết (Chương 4 — *Software Design*)
