Các giao thức và cách thức xử lý của HTTP server

- Các giao thức:

1. TCP: tạo kết nối giữa client và server ở cổng 8888.
2. HTTP/1.1: server nhận request và trả response, chỉ hỗ trợ phương thức GET và POST.
3. multipart/form-data: định dạng dữ liệu của request POST khi client upload file.

- Cách thức xử lý

1. Server tạo socket TCP, bind vào cổng 8888, listen và chờ kết nối bằng accept. Mỗi client kết nối đến được xử lý bởi một luồng riêng, xử lý một request rồi đóng kết nối.
2. Server nhận dữ liệu cho đến khi gặp dòng trống kết thúc phần header, sau đó tách phương thức và đường dẫn từ dòng đầu tiên của request.
3. Nếu là GET và đường dẫn là thư mục, server trả về trang HTML liệt kê nội dung thư mục.
4. Nếu là GET và đường dẫn kết thúc bằng dấu sao, server mở file tương ứng và gửi nội dung về kèm Content-Type và Content-Length. Nếu không mở được file thì trả về mã 500.
5. Nếu là POST, server đọc Content-Length và boundary. Sau khi nhận đủ dữ liệu, tách từng file theo boundary rồi ghi ra đĩa, rồi trả về 200.
