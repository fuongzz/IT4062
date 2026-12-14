# Biến thể 01 — Hệ thống đặt hàng (đúng đề thi thử của thầy)

Client–Server TCP, tối đa 32 client. 32 tài khoản `user01`..`user32` (**không mật khẩu**). Sản phẩm:

| Mã | Tên | Đơn giá | Tồn kho |
|---|---|---|---|
| P01 | Mouse | 100000 | 10 |
| P02 | Keyboard | 200000 | 20 |
| P03 | Monitor | 2000000 | 5 |

**Khi kết nối thành công, server gửi `200 OK`.** Mỗi dòng kết thúc bằng `\n`.

| Lệnh | Thành công |
|---|---|
| `LOGIN <username>` | `200 OK` |
| `LIST` | `200 OK`, các dòng `mã\|tên\|đơn giá\|tồn kho`, rồi `END` |
| `ORDER <product_id> <quantity>` | `200 OK <tổng tiền>` |
| `QUIT` | `200 OK`, đóng kết nối |

| Mã lỗi | Trường hợp |
|---|---|
| 400 BAD_REQUEST | Lệnh không tồn tại, sai cú pháp, số lượng không hợp lệ |
| 401 NOT_LOGGED_IN | Chưa đăng nhập |
| 403 INVALID_ACCOUNT | Tài khoản không tồn tại |
| 404 PRODUCT_NOT_FOUND | Sản phẩm không tồn tại |
| 409 INSUFFICIENT_STOCK | Không đủ hàng |
| 503 SERVER_BUSY | Đã đủ 32 kết nối |

Yêu cầu: **cho phép nhiều kết nối dùng cùng tài khoản**; tồn kho không âm khi nhiều client đặt đồng thời;
client đọc LIST đến dòng `END`. Nâng cao (0,5đ): xử lý lệnh bị chia nhỏ/gộp trong TCP.

```
S: 200 OK
C: LOGIN user01        S: 200 OK
C: LIST                S: 200 OK / P01|Mouse|100000|10 / P02|Keyboard|200000|20 / P03|Monitor|2000000|5 / END
C: ORDER P01 2         S: 200 OK 200000
C: ORDER P01 20        S: 409 INSUFFICIENT_STOCK
C: QUIT                S: 200 OK
```
