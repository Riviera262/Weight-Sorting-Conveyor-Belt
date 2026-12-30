# Weight-Sorting Conveyor Belt

Hệ thống băng tải cân và phân loại vật phẩm thành 3 nhóm theo khối lượng. Vật được cân bằng Load Cell + HX711, sau đó được servo đẩy lên băng tải và chuyển đến thùng tương ứng. Hệ thống sử dụng Arduino Uno, PlatformIO và Wokwi để mô phỏng.

## Phân loại

| Thùng | Loại | Khối lượng | Cách xử lý |
|---|---|---|---|
| Bin 1 | Nhẹ | < 100 g | Servo gạt |
| Bin 2 | Nặng | > 200 g | Servo gạt |
| Bin 3 | Đạt (vừa) | 100–200 g | Đi thẳng tới cuối băng |

Vật có khối lượng từ 20 g trở lên được nhận diện. Giá trị cân được làm tròn trước khi phân loại.

Giới hạn phân loại được lựa chọn dựa trên khả năng hoạt động của cơ cấu pusher và diverter trong mô hình thực tế, tránh yêu cầu các servo làm việc với tải quá lớn.

## Chức năng chính

- Cân vật bằng Load Cell và HX711. Chỉ chốt khối lượng khi giá trị cân ổn định trong 1,5 giây, với sai lệch cho phép 5 g.
- Khi khởi động, hệ thống kiểm tra băng tải và bàn cân trước khi tare. Ở trạng thái Ready, có thể nhấn START để tare lại.
- Pusher đẩy vật từ bàn cân lên băng tải.
- Phân loại vật và điều khiển diverter tương ứng. Bin 3 không sử dụng servo gạt.
- Theo dõi cảm biến tại các thùng để phát hiện vật đi sai vị trí hoặc vật xuất hiện bất thường.
- Sử dụng timeout để phát hiện trường hợp vật không đến cảm biến đích trong thời gian dự kiến.
- E-STOP được kiểm tra trước logic xử lý của các trạng thái khác. Khi nhấn, hệ thống dừng băng tải và đưa các servo về vị trí nghỉ.
- LCD 1602 I2C hiển thị trạng thái, khối lượng và thông báo lỗi.

## Sơ đồ trạng thái

```mermaid
stateDiagram-v2
    [*] --> Off
    Off --> Starting: START
    Starting --> Ready: Cân và băng trống, tare
    Ready --> Weighing: Phát hiện vật
    Weighing --> Ready: Vật được lấy ra
    Weighing --> OnBelt: Khối lượng ổn định
    OnBelt --> Delivering: Đến cảm biến đích
    Delivering --> Ready: Kết thúc xử lý
    Starting --> Jam: UNEXPECTED ITEM
    Ready --> Jam: UNEXPECTED ITEM
    Weighing --> Jam: UNEXPECTED ITEM
    OnBelt --> Jam: TIMEOUT / MISSED BIN
    Jam --> Starting: START
    EStop --> Starting: Nhả E-STOP và START
    Off --> EStop: E-STOP
    Starting --> EStop: E-STOP
    Ready --> EStop: E-STOP
    Weighing --> EStop: E-STOP
    OnBelt --> EStop: E-STOP
    Delivering --> EStop: E-STOP
    Jam --> EStop: E-STOP
```

E-STOP có độ ưu tiên cao nhất trong vòng lặp điều khiển. Khi được kích hoạt, hệ thống chuyển sang trạng thái EStop và chờ người vận hành nhả nút, sau đó nhấn START để khởi động lại.

## Tổ chức code

```text
src/
├── controllers/
│   ├── SystemController.h
│   └── SystemController.cpp
├── drivers/
│   ├── Belt.h / .cpp
│   ├── Button.h / .cpp
│   ├── Diverter.h / .cpp
│   ├── Display.h / .cpp
│   ├── LoadCell.h / .cpp
│   └── ProximitySensor.h / .cpp
├── services/
│   ├── TimeoutPlanner.h / .cpp
│   └── WeightClassifier.h / .cpp
├── config.h
├── types.h
└── main.cpp
```

- `drivers/`: Điều khiển trực tiếp phần cứng như motor, servo, nút nhấn, LCD, load cell và cảm biến.
- `services/`: Chứa logic phân loại khối lượng và tính toán thời gian vận chuyển dự kiến.
- `controllers/`: `SystemController` quản lý FSM và điều phối các module.
- `config.h`: Chứa chân kết nối và các thông số cấu hình.
- `types.h`: Định nghĩa các kiểu dữ liệu dùng chung.
- `main.cpp`: Khởi tạo các đối tượng và kết nối các module.

Chương trình sử dụng các đối tượng được khai báo tĩnh, không dùng `new` hoặc `malloc`, nhằm hạn chế việc cấp phát bộ nhớ động trên Arduino Uno (2 KB SRAM).

Các thao tác điều khiển chính sử dụng `millis()` thay vì chờ bằng `delay()`, giúp hệ thống tiếp tục kiểm tra cảm biến và nút nhấn trong quá trình vận hành. Một số thao tác tare của HX711 vẫn sử dụng hàm chờ đồng bộ.

## Phần cứng

- Arduino Uno R3.
- Load Cell + module HX711.
- Motor DC giảm tốc 12 V + driver L298N, điều khiển tốc độ bằng PWM.
- 2 servo MG996R dùng để gạt vật vào Bin 1 và Bin 2.
- 1 servo MG90S dùng để đẩy vật từ bàn cân lên băng tải.
- 3 cảm biến hồng ngoại HW-870 (TCRT5000), mỗi thùng một cảm biến.
- LCD 1602 I2C.
- Nút START loại NO.
- Nút E-STOP dạng nấm loại NC.

### Nguồn điện

Sử dụng adapter 12 V làm nguồn chính, chia thành các nhánh:

| Điện áp | Thiết bị | Ghi chú |
|---|---|---|
| 12 V | L298N và motor | Cấp trực tiếp từ adapter |
| 6 V | Các servo | Qua module LM2596 |
| 5 V | Arduino và mạch logic | Qua module LM2596 |

Tất cả các nhánh sử dụng chung GND.

Khi nạp chương trình qua USB, cần tránh đấu song song hai nguồn 5 V không được thiết kế để cấp chung. Thực hiện theo cách cấp nguồn đã kiểm tra trên mô hình.

`diagram.json` sử dụng breadboard để biểu diễn các điểm chia nguồn và kết nối. Breadboard trong sơ đồ không có nghĩa là toàn bộ mạch thực tế được lắp trên breadboard.

### Chân kết nối

| Chân Arduino | Chức năng |
|---|---|
| D2, D3 | HX711 SCK, DT |
| D4 | Servo pusher |
| D5 | L298N ENA (PWM) |
| D6, D7 | L298N IN1, IN2 |
| D8, D9 | Servo diverter Bin 1, Bin 2 |
| D10, D11, D12 | Cảm biến Bin 1, Bin 2, Bin 3 |
| A0 | START |
| A1 | E-STOP |
| A4, A5 | LCD SDA, SCL |

Các cảm biến HW-870 sử dụng VCC, GND và D0. Cấu hình hiện tại nhận mức LOW là phát hiện vật.

## Cách chạy

Project sử dụng PlatformIO. Môi trường mô phỏng được đặt làm mặc định để người dùng có thể kiểm tra chương trình trên Wokwi ngay sau khi mở project.

### 1. Mô phỏng Wokwi

Mặc định `platformio.ini` sử dụng:

```ini
[platformio]
default_envs = sim
```

Môi trường `sim` bật cờ `SIM_SENSORS`.

Các bước thực hiện:

1. Mở project bằng VS Code có cài PlatformIO và Wokwi.
2. Build chương trình:

   ```bash
   pio run
   ```

3. Mở Command Palette bằng F1.
4. Chọn `Wokwi: Start Simulator`.
5. Nhấn START để khởi động hệ thống.
6. Sử dụng thanh trượt HX711 trong Wokwi để thay đổi khối lượng vật.
7. Khi băng tải đang chạy, mở Serial Monitor với baud rate 115200 và nhập:
   - `1`: Giả lập cảm biến Bin 1.
   - `2`: Giả lập cảm biến Bin 2.
   - `3`: Giả lập cảm biến Bin 3.

Trong chế độ mô phỏng, các cảm biến được kích hoạt thông qua Serial thay vì đọc trực tiếp tín hiệu từ chip cảm biến trên sơ đồ Wokwi.

### 2. Nạp chương trình vào Arduino Uno

Project có môi trường `uno` riêng, không bật `SIM_SENSORS`.

Kết nối Arduino qua USB, kiểm tra cổng nạp và thực hiện:

```bash
pio run -e uno -t upload
```

Nếu cần mở Serial Monitor:

```bash
pio device monitor -b 115200
```

Hệ số load cell trong hai môi trường được cấu hình riêng:

| Môi trường | Hệ số |
|---|---:|
| Mô phỏng (`sim`) | 0.42 |
| Phần cứng (`uno`) | -407.0 |

Hệ số thực tế phụ thuộc vào load cell và cách đấu dây A+/A-. Khi thay đổi load cell hoặc cách đấu nối, cần hiệu chuẩn lại.

Không cần xóa `SIM_SENSORS` trong source hoặc sửa cấu hình môi trường mô phỏng để nạp Arduino thật. Chỉ cần chọn đúng environment `uno`.

## Tính toán thời gian vận chuyển

Do motor không có encoder, hệ thống không đo trực tiếp vị trí của vật trên băng tải. Thay vào đó, `TimeoutPlanner` ước lượng thời gian vật di chuyển dựa trên khoảng cách và khối lượng.

Hệ số giảm tốc:

```text
factor = clamp(1 - 0.0003 × gram, 0.5, 1.0)
```

Tốc độ ước lượng:

```text
speed = 50 mm/s × factor
```

Thời gian dự kiến:

```text
expected = 1000 ms + distance / speed × 1000
allowed  = expected + 2000 ms
```

Khoảng cách từ vị trí bắt đầu đến các cảm biến đích:

| Thùng | Khoảng cách |
|---|---:|
| Bin 1 | 180 mm |
| Bin 2 | 350 mm |
| Bin 3 | 550 mm |

Ví dụ với vật nặng 250 g, thuộc Bin 2:

```text
factor = 1 - 0.0003 × 250 = 0.925

speed = 50 × 0.925 = 46.25 mm/s

expected ≈ 1000 + (350 / 46.25 × 1000)
        ≈ 8568 ms

allowed ≈ 10568 ms
```

Nếu vật không đến cảm biến đích trước thời hạn cho phép, hệ thống chuyển sang Jam và hiển thị lỗi TIMEOUT.

## Kiểm thử

### Phần cứng thực tế

- Sử dụng ba mẫu vật là các hộp đinh có khối lượng thuộc ba nhóm phân loại.
- Kiểm tra khả năng cân, phân loại và đưa vật đến đúng thùng.
- Kiểm tra hoạt động của pusher và hai diverter.
- Kiểm tra nút START và E-STOP.
- Kiểm tra khả năng phát hiện vật tại các cảm biến đích.

### Mô phỏng

Các trường hợp được kiểm tra:

- Ba dải khối lượng được phân loại đúng và hệ thống trở về Ready.
- Nhấc vật ra khi đang cân nhưng chưa chốt khối lượng: quay về Ready.
- Không kích hoạt cảm biến đích: báo TIMEOUT.
- Vật được phân vào Bin 1 nhưng kích hoạt cảm biến Bin 2 hoặc Bin 3: báo MISSED BIN.
- Kích hoạt cảm biến khi hệ thống chưa đưa vật lên băng: báo UNEXPECTED ITEM.
- Nhấn E-STOP trong quá trình vận hành: dừng băng tải và đưa servo về vị trí nghỉ.
- Nhả E-STOP và nhấn START: hệ thống khởi động lại và kiểm tra điều kiện trước khi trở về Ready.

## Hạn chế

- Mỗi lượt chỉ xử lý một vật. Chưa hỗ trợ nhiều vật cùng lúc trên băng tải.
- Không có encoder nên thời gian vận chuyển chỉ là ước lượng. Tốc độ thực tế có thể thay đổi theo tải, nguồn điện và đặc tính motor.
- Chưa có cảm biến xác nhận vật thực sự đã rơi vào thùng sau khi servo gạt. Nếu servo gạt trượt, hệ thống không thể xác nhận trực tiếp.
- MISSED BIN chỉ phát hiện được khi vật kích hoạt cảm biến của một thùng phía sau trước khi timeout. Với thông số hiện tại, TIMEOUT có thể xảy ra trước trong một số tình huống.
- Thời gian xử lý Delivering chưa hoàn toàn đồng nhất: `DELIVER_SHOW_MS` là 1,5 giây, trong khi diverter giữ vị trí gạt 2,5 giây và Bin 3 được cấu hình chạy thêm 2 giây. Tuy nhiên, trạng thái Delivering có thể kết thúc sau 1,5 giây và dừng băng trước khi các khoảng thời gian còn lại hoàn tất. Đây là điểm cần điều chỉnh nếu tiếp tục phát triển hệ thống.
- Không nên đặt vật lên cân khi cấp nguồn vì LoadCell thực hiện tare trong quá trình khởi tạo.
- Tare sử dụng thao tác chờ HX711, có thể chặn chương trình khoảng 1 giây. Trong thời gian này, E-STOP chưa được xử lý bởi vòng lặp điều khiển.
- E-STOP hiện được xử lý bằng phần mềm thông qua Arduino. Nếu Arduino treo hoặc driver gặp lỗi, việc dừng bằng phần mềm không còn được đảm bảo. Mô hình chưa có mạch E-STOP độc lập để ngắt nguồn động lực.
- Servo có thể rung hoặc phát tiếng kêu trong một số trường hợp. Chưa xác định đầy đủ nguyên nhân.
- HW-870 có khoảng cách phát hiện ngắn và tín hiệu phản xạ phụ thuộc vào màu sắc, vật liệu và bề mặt vật. Các vật quá tối hoặc hấp thụ hồng ngoại mạnh có thể làm giảm khả năng phát hiện.

## Hướng phát triển

- Bổ sung encoder để đo tốc độ và quãng đường thực tế thay vì chỉ ước lượng bằng timer.
- Bổ sung cảm biến đầu vào và cơ chế hàng đợi để xử lý nhiều vật.
- Bổ sung cảm biến xác nhận vật đã vào đúng thùng.
- Điều chỉnh lại trình tự và thời gian Delivering để đồng nhất với thời gian hoạt động của servo và băng tải.
- Bổ sung mạch E-STOP phần cứng độc lập, sử dụng relay hoặc contactor phù hợp để ngắt nguồn động lực mà không phụ thuộc vào chương trình Arduino.
- Đánh giá và lựa chọn cảm biến phù hợp hơn với các vật có màu sắc, vật liệu và đặc tính phản xạ khác nhau.