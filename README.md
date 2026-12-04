# STM32F103C8T6 FreeRTOS Industrial Controller

Firmware điều khiển và giám sát công nghiệp chạy trên vi điều khiển **STM32F103C8T6** với hệ điều hành thời gian thực **FreeRTOS (CMSIS-OS v2)**, phát triển trên **STM32CubeIDE**.

---

## Tính năng chính

- **Thu thập dữ liệu cảm biến đa nhiệm:**
  - Đọc cảm biến nhiệt độ & độ ẩm **DHT22** sử dụng Timer `TIM3` tạo trễ micro-giây (`delay_us`) và bảo vệ vùng găng (`taskENTER_CRITICAL` / `taskEXIT_CRITICAL`) để đảm bảo độ chính xác xung 1-Wire.
  - Đọc giá trị analog cảm biến khí gas/khói **MQ2** qua `ADC1` (Channel 7).
- **Điều khiển tải công nghiệp:**
  - Điều khiển độc lập 2 kênh **Relay** (`RELAY1`, `RELAY2`) và 2 kênh **MOSFET** (`MOSFET1`, `MOSFET2`).
  - Tự động đưa toàn bộ thiết bị về trạng thái tắt an toàn khi khởi động.
- **Giao tiếp & đóng gói bản tin tối ưu:**
  - Giao tiếp với Gateway/Host qua `USART3`.
  - Sử dụng cơ chế đóng gói lệnh 32-bit qua `osMessageQueue` (`CommandQueueHandle`, `TelemetryQueueHandle`) và đồng bộ cảnh báo khói bằng `EventGroupHandle_t` (`AlertEvent`).

---

## Cấu hình phần cứng & ngoại vi (`stm32f103c8t6.ioc`)

| Ngoại vi / Nhóm chân | Chức năng | Ghi chú |
| :--- | :--- | :--- |
| `ADC1` (`Channel 7`) | Đọc tín hiệu analog cảm biến khói MQ2 | Single conversion, 12-bit right-aligned |
| `TIM3` | Tạo bộ đếm thời gian `1 us` | Dùng để đọc giao thức 1-Wire của DHT22 |
| `USART3` | Giao tiếp nối tiếp với Gateway / ESP32 / PC | Nhận lệnh điều khiển và gửi telemetry |
| `GPIO` (`TEMP_Pin`) | Chân dữ liệu cảm biến DHT22 | Tự động chuyển đổi Output Push-Pull / Input Pull-Up |
| `GPIOA` (`RELAY1_Pin`, `RELAY2_Pin`, `MOSFET1_Pin`, `MOSFET2_Pin`) | Ngõ ra điều khiển tải | Điều khiển bật/tắt Relay và MOSFET |

---

## Kiến trúc FreeRTOS

Hệ thống được chia thành 4 tác vụ (Tasks) giao tiếp thông qua hàng đợi và nhóm sự kiện định nghĩa trong `Core/Inc/shared_data.h` và `Core/Src/main.c`:

| Task | Độ ưu tiên | Stack Size | Nhiệm vụ chính (`Core/Src/`) |
| :--- | :--- | :--- | :--- |
| `SensorTask` | `osPriorityHigh` | `256 * 4` bytes | Đọc DHT22 & ADC MQ2 (`sensor_app.c`), đẩy dữ liệu vào `TelemetryQueueHandle`, bật cờ `SMOKE_ALERT_BIT` khi có cảnh báo |
| `UartRxTask` | `osPriorityAboveNormal` | `256 * 4` bytes | Nhận và giải mã lệnh từ `USART3`, đẩy vào `CommandQueueHandle` (`uart_app.c`) |
| `ControlTask` | `osPriorityNormal` | `128 * 4` bytes | Đọc `CommandQueueHandle` để bật/tắt `RELAY1/2`, `MOSFET1/2` (`control_app.c`) |
| `UartTxTask` | `osPriorityNormal` | `256 * 4` bytes | Lấy bản tin từ `TelemetryQueueHandle` và truyền qua `USART3` (`uart_app.c`) |

### Giao thức đóng gói bản tin 32-bit (`shared_data.h`)

Mỗi phần tử trong queue là một giá trị `uint32_t` được đóng gói theo định dạng:

```c
PACK_MSG(cmd, id, payload) // [cmd: 8 bit][id: 8 bit][payload: 16 bit]
```

| Mã lệnh (`cmd`) | Hằng số | Mô tả |
| :--- | :--- | :--- |
| `0x01` | `CMD_TURN_ON_RELAY` | Bật Relay theo `id` |
| `0x02` | `CMD_TURN_OFF_RELAY` | Tắt Relay theo `id` |
| `0x03` | `CMD_TURN_ON_MOSFET` | Bật MOSFET theo `id` |
| `0x04` | `CMD_TURN_OFF_MOSFET` | Tắt MOSFET theo `id` |
| `0x05` | `CMD_UPDATE_TEMP` | Cập nhật dữ liệu nhiệt độ |
| `0x06` | `CMD_UPDATE_HUMID` | Cập nhật dữ liệu độ ẩm |
| `0x07` | `CMD_SYNC_RELAY` | Đồng bộ trạng thái Relay |
| `0x08` | `CMD_SYNC_MOSFET` | Đồng bộ trạng thái MOSFET |
| `0x09` | `CMD_SMOKE_ALERT` | Cảnh báo khói khẩn cấp (`SMOKE_ALERT_BIT`) |
| `0x0A` | `CMD_MQ2_ANALOG` | Giá trị ADC cảm biến MQ2 |

---

## Cấu trúc thư mục

```text
stm32f103c8t6-freertos-industrial-controller/
├── .project / .cproject / .mxproject
├── stm32f103c8t6.ioc
├── STM32F103C8TX_FLASH.ld
├── Core/
│   ├── Inc/
│   │   ├── FreeRTOSConfig.h
│   │   ├── main.h
│   │   ├── shared_data.h
│   │   ├── sensor_app.h
│   │   ├── control_app.h
│   │   └── uart_app.h
│   ├── Src/
│   │   ├── main.c
│   │   ├── freertos.c
│   │   ├── sensor_app.c
│   │   ├── control_app.c
│   │   └── uart_app.c
│   └── Startup/
│       └── startup_stm32f103c8tx.s
├── Drivers/
└── Middlewares/
```

---

## Hướng dẫn biên dịch & nạp code

1. Mở **STM32CubeIDE**, chọn **File -> Open Projects from File System...** và trỏ tới thư mục dự án.
2. Nhấn **Project -> Build Project** để biên dịch firmware.
3. Kết nối mạch nạp **ST-Link V2** vào cổng SWD (`SWDIO`, `SWCLK`, `NRST`, `GND`, `3.3V`) của STM32F103C8T6.
4. Nhấn **Run -> Debug** hoặc **Run -> Run** để nạp firmware xuống chip.
