# Máy hiện sóng (scope): kế hoạch phần cứng

> **Chưa có firmware.** Tài liệu này chỉ chốt chân và hướng thiết kế để không đụng chân với các khối khác.

## 1. Giới hạn của board Pico 2 (RP2350A)

- Chỉ còn đủ chân cho **1 kênh ADC 8 bit** (GP14–GP21) + clock (GP22), cạnh bus DAC 8 bit (GP6–GP13) của máy phát sóng.
- 2 kênh hoặc ADC 10–16 bit cần board **RP2350B** (48 GPIO). Bảng chân cũ dùng GP23/GP24 cho bus ADC và clock: trên Pico 2 các chân này không ra header.
- Xung nhịp mặc định 150 MHz. Đọc bus 8 bit bằng PIO + DMA thực tế đạt vài chục MSPS; con số 100 MSPS cần ép xung và chưa được kiểm chứng.

## 2. Chân dành sẵn

| Chân RP2350 | Nối tới |
| :--- | :--- |
| GP14–GP21 | D0–D7 của ADC (D0 = GP14) |
| GP22 | Clock lấy mẫu (CLK của ADC) |

ADC gợi ý: **AD9280** (1 kênh, 8 bit, 32 MSPS, nuôi 3.3 V, dễ hàn hơn) hoặc **AD9288** dùng một kênh (CLKA, D0A–D7A; nối OEB và PWDN xuống GND, kênh B bỏ trống). Ngõ ra số của ADC phải là mức 3.3 V.

## 3. Mạch vào (AFE), mỗi kênh

```text
 BNC ──[AC/DC: tụ 0.1 µF / nối tắt]──[phân áp 1 MΩ: 900k + 100k]──┬──[op-amp đệm]──► ADC IN
                                                                  │
                                                           diode kẹp BAT54S về 0 V / 3.3 V
```

- Phân áp 1:10 cho dải ±15 V; muốn đo 60 V cần thêm nấc suy giảm (rơ-le hoặc công tắc).
- Op-amp đệm băng thông ≥ 5 lần tần số muốn xem (AD8065, OPA356…). Cần dịch mức để tín hiệu ±V nằm trong dải ngõ vào của ADC.
- Tụ bù song song với trở 900 kΩ để phẳng đáp ứng tần số (chỉnh bằng sóng vuông 1 kHz).
