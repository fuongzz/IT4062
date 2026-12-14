# Biến thể 07 — Đấu giá

Tài khoản `user01..user03` / `123456`. **Khi kết nối, server gửi `200 OK`.** Món đấu giá (giá khởi điểm):
1 Laptop 500, 2 Phone 300, 3 Watch 200, 4 Camera 400, 5 Bike 150.

| Lệnh | Thành công |
|---|---|
| `LOGIN <user> <pass>` | `200 OK` |
| `ITEMS` | `200 OK`, các dòng `id\|tên\|giá hiện tại\|người dẫn đầu (NONE)`, rồi `END` |
| `BID <id> <price>` | `200 OK <id> <price>` |
| `MY_BIDS` | `200 OK 1,3` (các món đang dẫn đầu) hoặc `200 OK NONE` |
| `QUIT` | `200 OK` |

| Mã lỗi | Trường hợp |
|---|---|
| 400 BAD_REQUEST | Sai lệnh/cú pháp, giá không phải số nguyên dương |
| 401 NOT_LOGGED_IN / INVALID_LOGIN | Chưa đăng nhập / sai tài khoản |
| 404 ITEM_NOT_FOUND | Món không tồn tại |
| 409 BID_TOO_LOW | Giá ≤ giá hiện tại |
| 409 ALREADY_LEADING | Đang dẫn đầu món đó rồi |
| 503 SERVER_BUSY | Đủ 32 kết nối |

Yêu cầu: giá đặt **giữ nguyên khi người đặt thoát**; nhiều client cùng BID một món → chỉ giá cao hơn được nhận.
