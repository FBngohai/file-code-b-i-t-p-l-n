/*
 * DE TAI 14 - QUAN LY VA XU LY DON HANG
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID 16// chuỗi tối đa 15 ký tự + '\0'
#define MAX_CUSTOMER_ID 80
#define MAX_TIME 16

typedef enum {// trạng thái đơn
    STATUS_PENDING,// đang chờ xử lý
    STATUS_PROCESSED,// đã xử lý
    STATUS_CANCELED// đã hủy
} TrangThaiDon;

typedef struct {
    char id[MAX_ID];// chuỗi tối đa 15 ký tự + '\0'
    char customer_id[MAX_CUSTOMER_ID];// chuỗi tối đa 79 ký tự + '\0'
    char placed_at[MAX_TIME];// chuỗi tối đa 15 ký tự + '\0'
    long long total;// số nguyên 64-bit (tiền lớn)
    TrangThaiDon status;// trạng thái đơn
} DonHang;

/* 1. Linked List: moi nut giu mot don hang va nut tiep theo. */
typedef struct NutDonHang NutDonHang;// khai báo trước
struct NutDonHang {// mỗi nút giữ một đơn hàng
    DonHang order;// dữ liệu
    NutDonHang *next;// con trỏ tới nút tiếp theo
};

/* 2. Queue: cac nut nay tro toi don hang trong Linked List. */
typedef struct NutHangDoi NutHangDoi;// khai báo trước
struct NutHangDoi {// mỗi nút trỏ tới một đơn hàng trong Linked List
    NutDonHang *order_node;// con trỏ tới nút đơn hàng trong Linked List
    NutHangDoi *next;// con trỏ tới nút tiếp theo trong Queue
};

/* 3. Stack: dinh Stack luon la don bi huy gan nhat. */
typedef struct NutNganXep NutNganXep;// khai báo trước
struct NutNganXep {// mỗi nút trỏ tới một đơn hàng trong Linked List
    NutDonHang *order_node;
    NutNganXep *next;
};

typedef struct {// hệ thống quản lý đơn hàng
    NutDonHang *orders;// danh sách liên kết các đơn hàng
    NutHangDoi *queue_front;// con trỏ tới nút đầu tiên trong Queue
    NutHangDoi *queue_rear;// con trỏ tới nút cuối cùng trong Queue
    NutNganXep *canceled_top;// con trỏ tới nút trên cùng trong Stack
    int next_order_number;// số thứ tự tiếp theo để tạo mã đơn hàng mới
} HeThongDonHang;

static const char *tenTrangThai(TrangThaiDon status) {// trả về chuỗi mô tả trạng thái đơn
    switch (status) {
        case STATUS_PENDING: return "CHO_XU_LY";// đang chờ xử lý
        case STATUS_PROCESSED: return "DA_XU_LY";
        case STATUS_CANCELED: return "DA_HUY";
        default: return "KHONG_RO";
    }
}

static void catXuongDong(char *text) {// cắt bỏ ký tự xuống dòng ở cuối chuỗi
    size_t length = strcspn(text, "\r\n");// tìm vị trí ký tự xuống dòng đầu tiên
    text[length] = '\0';// thay thế ký tự xuống dòng bằng ký tự kết thúc chuỗi
}

static int docMotDong(const char *prompt, char *buffer, size_t size) {// đọc một dòng từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    for (;;) {// vòng lặp để hỏi lại nếu dữ liệu không hợp lệ
        printf("%s", prompt);// in ra lời nhắc
        if (fgets(buffer, (int)size, stdin) == NULL) return 0;// hết dữ liệu
        if (strchr(buffer, '\n') == NULL) {// nếu không có ký tự xuống dòng, nghĩa là dữ liệu quá dài
            fprintf(stderr, "Du lieu qua dai. Hay nhap lai.\n");// in ra thông báo lỗi
            int ch = getchar(); // nhìn ký tự kế tiếp
            if (ch != '\n' && ch != EOF) {// vẫn còn chữ thừa
                while ((ch = getchar()) != '\n' && ch != EOF) {}// đọc bỏ hết phần thừa
                puts("Du lieu qua dai. Hay nhap lai.");
                continue;// quay lại hỏi từ đầu
            }
        }
        catXuongDong(buffer);
        char *start = buffer + strspn(buffer, " \t");// bỏ qua space/tab ở đầu
        size_t len = strlen(start);
        while (len && (start[len - 1] == ' ' || start[len - 1] == '\t')) --len; // lùi len để bỏ ở cuối
        memmove(buffer, start, len);// dời chuỗi về đầu buffer
        buffer[len] = '\0';
        return 1;
    }
}
static int docChuoiKhongRong(const char *prompt, char *buffer, size_t size) {// đọc một chuỗi không rỗng từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    do {
        if (!docMotDong(prompt, buffer, size)) return 0;// hết dữ liệu
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {// người dùng muốn quay lại menu trước
            return 0;// trả về 0 để báo hủy thao tác
        }
        if (buffer[0] == '\0') {// rỗng thì hỏi lại
            printf("Du lieu khong duoc de trong. Hay nhap lai.\n");
        }
    } while (buffer[0] == '\0');// nếu không rỗng thì trả về 1 để báo có dữ liệu hợp lệ
    return 1;// có dữ liệu hợp lệ
}

static int docSoNguyen(const char *prompt, int minimum, int maximum) {// đọc một số nguyên từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    char buffer[64];// bộ đệm để đọc chuỗi từ stdin
    char *end;// con trỏ để xác định vị trí ký tự không phải số trong chuỗi
    long value;// biến để lưu giá trị số nguyên đọc được

    for (;;) {
        if (!docMotDong(prompt, buffer, sizeof(buffer))) return 0;// hết dữ liệu
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {// người dùng muốn quay lại menu trước
            return -1;
        }
        errno = 0;// đặt errno về 0 trước khi gọi strtol để kiểm tra lỗi
        end = NULL;// đặt con trỏ end về NULL trước khi gọi strtol
        value = strtol(buffer, &end, 10);//strtol: chuyển chuỗi sang số nguyên, end trỏ vào ký tự đầu tiên không phải số

        while (end != NULL && (*end == ' ' || *end == '\t')) {// bỏ qua khoảng trắng ở cuối chuỗi
            ++end;// di chuyển con trỏ end sang ký tự tiếp theo
        }
        if (errno == 0 && end != buffer && end != NULL && *end == '\0'&& //đã đọc hết cả chuỗi, không còn ký tự lạ phía sau errno == 0	không bị tràn số (số quá lớn) &&end != buffer là đã đọc được ít nhất 1 chữ số
            value >= minimum && value <= maximum) { //nằm trong khoảng cho phép
            return (int)value;// trả về giá trị số nguyên đọc được
        }
        printf("Vui long nhap so tu %d den %d.\n", minimum, maximum);
    }
}

static long long docSoTien(const char *prompt) {// đọc một số nguyên dương từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    char buffer[64];// bộ đệm để đọc chuỗi từ stdin
    char *end;// Trỏ tới vị trí strtoll() dừng chuyển đổi
    long long value;//  Lưu giá trị số nguyên do strtoll() trả về

    for (;;) {
        if (!docMotDong(prompt, buffer, sizeof(buffer))) return -1;
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {
            return -1;
        }
        errno = 0;// đặt errno về 0 trước khi gọi strtoll để kiểm tra lỗi
        end = NULL;
        value = strtoll(buffer, &end, 10);

        while (end != NULL && (*end == ' ' || *end == '\t')) {
            ++end;
        }
        if (errno == 0 && end != buffer && end != NULL && *end == '\0' &&
            value > 0) {
            return value;
        }
        printf("Vui long nhap so tien nguyen duong.\n");
    }
}
static int kiemTraGioHopLe(const char *text) {
    if (strlen(text) != 5 || text[2] != ':') {// phải dài 5 và có ':' ở giữa
        return 0;
    }
    if (text[0] < '0' || text[0] > '2' || text[1] < '0' || text[1] > '9' ||
        text[3] < '0' || text[3] > '5' || text[4] < '0' || text[4] > '9') {
        return 0;
    }
    return (text[0] - '0') * 10 + (text[1] - '0') < 24;// trừ ký tự để ra số thật
}

static int docGio(const char *prompt, char *buffer, size_t size) {
    for (;;) {
        if (!docChuoiKhongRong(prompt, buffer, size)) {
            return 0;
        }
        if (kiemTraGioHopLe(buffer)) {
            return 1;
        }
        printf("Thoi gian khong hop le. Hay nhap dang HH:MM (vd 08:30).\n");
    }
}

static int themVaoHangDoi(HeThongDonHang *system, NutDonHang *order_node);// thêm một đơn hàng vào cuối Queue

static int themDonVaoDanhSach(HeThongDonHang *system, const DonHang *order) {// thêm một đơn hàng vào cuối danh sách liên kết
    NutDonHang *node;// nút mới để thêm vào danh sách liên kết
    NutDonHang *tail;// con trỏ tới nút cuối cùng trong danh sách liên kết

    node = (NutDonHang *)calloc(1, sizeof(NutDonHang));
    if (node == NULL) {// hết bộ nhớ thì xin thất bại
        return 0;
    }
    node->order = *order;// chép nội dung đơn vào nút

    if (system->orders == NULL) {// danh sách rỗng
        system->orders = node;// nút mới thành head
    } else {
        tail = system->orders;
        while (tail->next != NULL) {// đi đến nút cuối
            tail = tail->next;
        }
        tail->next = node;// gắn nút mới sau nút cuối
    }

    if (!themVaoHangDoi(system, node)) {// nếu không thêm được vào Queue thì xóa nút vừa tạo
        if (system->orders == node) {// nếu nút vừa tạo là nút đầu tiên thì danh sách rỗng
            system->orders = NULL;// danh sách rỗng
        } else {// nếu nút vừa tạo không phải là nút đầu tiên thì tìm nút trước đó để gỡ nút vừa tạo
            tail->next = NULL;
        }
        free(node);
        return 0;
    }
    return 1;
}

static int khoiTaoDuLieuMau(HeThongDonHang *system) {// tạo dữ liệu mẫu để kiểm tra
    const DonHang mau[] = {
        {"DH001", "KH01", "09:15", 250000, STATUS_PENDING},
        {"DH002", "KH02", "08:30", 850000, STATUS_PENDING},
        {"DH003", "KH03", "10:05", 180000, STATUS_PENDING},
        {"DH004", "KH01", "07:45", 420000, STATUS_PENDING},
        {"DH005", "KH04", "11:00", 195000, STATUS_PENDING},
        {"DH006", "KH05", "08:30", 850000, STATUS_PENDING}
    };
    for (size_t i = 0; i < sizeof(mau) / sizeof(mau[0]); ++i) {
        if (!themDonVaoDanhSach(system, &mau[i])) return 0;
        system->next_order_number++;
    }
    return 1;
}
/* ==================== QUEUE ==================== */

static int themVaoHangDoi(HeThongDonHang *system, NutDonHang *order_node) {// thêm một đơn hàng vào cuối Queue
    NutHangDoi *node = (NutHangDoi *)malloc(sizeof(NutHangDoi));// cấp phát bộ nhớ cho nút Queue mới

    if (node == NULL) {// hết bộ nhớ thì xin thất bại
        return 0;
    }
    node->order_node = order_node;// trỏ tới nút đơn hàng trong Linked List
    node->next = NULL;// nút mới sẽ là nút cuối cùng nên next = NULL

    if (system->queue_rear == NULL) {
        system->queue_front = node;// nếu Queue rỗng thì front và rear đều trỏ tới nút mới
        system->queue_rear = node;// rear trỏ tới nút mới
    } else {// nếu Queue không rỗng thì gắn nút mới vào sau nút cuối
        system->queue_rear->next = node;// gắn sau nút cuối
        system->queue_rear = node;// rear dời sang nút mới
    }
    return 1;
}

static NutDonHang *layRaKhoiHangDoi(HeThongDonHang *system) {// lấy một đơn hàng từ đầu Queue
    NutHangDoi *front_node;// con trỏ tới nút đầu tiên trong Queue
    NutDonHang *order_node;// con trỏ tới nút đơn hàng trong Linked List

    if (system->queue_front == NULL) {// Queue rỗng thì trả về NULL
        return NULL;// không có đơn hàng nào để lấy ra
    }

    front_node = system->queue_front;// lưu lại nút đầu tiên trong Queue
    order_node = front_node->order_node;// lưu lại nút đơn hàng trong Linked List
    system->queue_front = front_node->next;// dời front sang nút tiếp theo
    if (system->queue_front == NULL) {// nếu Queue rỗng sau khi lấy ra thì rear cũng phải NULL
        system->queue_rear = NULL;// rear cũng trỏ tới NULL
    }
    free(front_node);// giải phóng bộ nhớ cho nút Queue đã lấy ra
    return order_node;// trả về nút đơn hàng trong Linked List
}

/* Huy mot don dang nam trong Queue, sau do dua don vao Stack. */
static NutDonHang *goDonKhoiHangDoiTheoMa(HeThongDonHang *system,// tìm và gỡ một đơn hàng ra khỏi Queue theo mã đơn hàng
                                          const char *order_id) {// trả về con trỏ tới nút đơn hàng trong Linked List nếu tìm thấy, NULL nếu không tìm thấy
    NutHangDoi *current = system->queue_front;// con trỏ tới nút hiện tại trong Queue
    NutHangDoi *previous = NULL;// con trỏ tới nút trước đó trong Queue

    while (current != NULL) {
        if (strcmp(current->order_node->order.id, order_id) == 0) {// tìm thấy đơn hàng cần gỡ
            NutDonHang *order_node = current->order_node;// lưu lại con trỏ tới nút đơn hàng trong Linked List

            if (previous == NULL) {
                system->queue_front = current->next;// nếu nút cần gỡ là nút đầu tiên thì dời front sang nút tiếp theo
            } else {
                previous->next = current->next;// nếu nút cần gỡ không phải là nút đầu tiên thì nối nút trước đó với nút tiếp theo của nút cần gỡ
            }
            if (system->queue_rear == current) {
                system->queue_rear = previous;// nếu nút cần gỡ là nút cuối cùng thì dời rear sang nút trước đó
            }
            free(current);// giải phóng bộ nhớ cho nút Queue đã gỡ
            return order_node;
        }
        previous = current;// lưu lại nút trước đó
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong Queue
    }
    return NULL;// không tìm thấy đơn hàng cần gỡ
}

/* ==================== STACK ==================== */

static int dayVaoNganXep(HeThongDonHang *system, NutDonHang *order_node) {// thêm một đơn hàng vào đầu Stack
    NutNganXep *node = (NutNganXep *)malloc(sizeof(NutNganXep));// cấp phát bộ nhớ cho nút Stack mới

    if (node == NULL) {
        return 0;// hết bộ nhớ thì xin thất bại
    }
    node->order_node = order_node;// trỏ tới nút đơn hàng trong Linked List
    node->next = system->canceled_top;// nút mới sẽ trỏ tới nút trên cùng hiện tại
    system->canceled_top = node;// dời top sang nút mới
    return 1;// thành công
}

static NutDonHang *layRaKhoiNganXep(HeThongDonHang *system) {
    NutNganXep *top_node;
    NutDonHang *order_node;

    if (system->canceled_top == NULL) {
        return NULL;// Stack rỗng thì trả về NULL
    }

    top_node = system->canceled_top;
    order_node = top_node->order_node;
    system->canceled_top = top_node->next;
    free(top_node);
    return order_node;
}

/* ==================== LINKED LIST + TAO DON ==================== */

static int taoDonHang(HeThongDonHang *system) {
    NutDonHang *node;
    NutDonHang *tail = NULL;
    char customer_id[MAX_CUSTOMER_ID];
    char placed_at[MAX_TIME];

    node = (NutDonHang *)calloc(1, sizeof(NutDonHang));
    if (node == NULL) {
        printf("Khong du bo nho de tao don.\n");
        return 0;
    }

    printf("Nhap B de huy thao tac va quay lai menu truoc.\n");
    if (!docChuoiKhongRong("Ma khach hang: ", customer_id, sizeof(customer_id)) ||
        !docGio("Thoi gian dat (HH:MM): ", placed_at, sizeof(placed_at))) {
        free(node);
        printf("Da huy thao tac.\n");
        return 0;
    }
    node->order.total = docSoTien("Tong tien: ");
    if (node->order.total < 0) {
        free(node);
        printf("Da huy thao tac.\n");
        return 0;
    }

    if (system->next_order_number == INT_MAX) {//Hết mã đơn
        free(node);
        puts("Da het ma don hang.");
        return 0;
    }
    snprintf(node->order.id, sizeof(node->order.id),
             "DH%03d", system->next_order_number++);

    strncpy(node->order.customer_id, customer_id, sizeof(node->order.customer_id) - 1);
    strncpy(node->order.placed_at, placed_at,
            sizeof(node->order.placed_at) - 1);
    node->order.status = STATUS_PENDING;

    /* Noi node vao cuoi Linked List. */
    if (system->orders == NULL) {
        system->orders = node;
    } else {
        tail = system->orders;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = node;
    }

    /* Don moi duoc dua vao cuoi Queue. */
    if (!themVaoHangDoi(system, node)) {
        printf("Khong du bo nho de them don vao Queue.\n");
        if (system->orders == node) {
            system->orders = NULL;
        } else {
            tail->next = NULL;
        }
        free(node);
        return 0;
    }


    printf("Da tao don %s. Don dang o trang thai CHO_XU_LY.\n",
           node->order.id);
    return 1;
}

/* ==================== HIEN THI ==================== */

static void inMotDon(const DonHang *order) {
    printf("%-6s | %-20s | %-5s | %10lld | %s\n",
           order->id,
           order->customer_id,
           order->placed_at,
           order->total,
           tenTrangThai(order->status));
}

static void inTieuDeBang(void) {
    printf("%-6s | %-20s | %-5s | %10s | %s\n",
           "MA_DON", "MA_KH", "GIO", "TONG_TIEN", "TRANG_THAI");
    printf("---------------------------------------------------------------------\n");
}

static void hienThiDanhSachLienKet(const HeThongDonHang *system) {
    const NutDonHang *current = system->orders;

    printf("\nDANH SACH LIEN KET\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Danh sach dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order);
        current = current->next;
    }
}

static void hienThiHangDoi(const HeThongDonHang *system) {
    const NutHangDoi *current = system->queue_front;

    printf("\nQUEUE - xu ly vao truoc ra truoc\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Queue dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order_node->order);
        current = current->next;
    }
}

static void hienThiNganXep(const HeThongDonHang *system) {
    const NutNganXep *current = system->canceled_top;

    printf("\nSTACK - don huy gan nhat nam o tren cung\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Stack dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order_node->order);
        current = current->next;
    }
}

static void xuLyDonTiepTheo(HeThongDonHang *system) {
    NutDonHang *order_node = layRaKhoiHangDoi(system);

    if (order_node == NULL) {
        printf("Khong co don nao trong Queue.\n");
        return;
    }
    order_node->order.status = STATUS_PROCESSED;
    printf("Da xu ly don %s - %s.\n",
           order_node->order.id, order_node->order.customer_id);
}

static void huyDonDangCho(HeThongDonHang *system) {
    char order_id[MAX_ID];
    NutDonHang *order_node;

    printf("Nhap B de quay lai menu truoc.\n");
    if (!docChuoiKhongRong("Nhap ma don muon huy (vi du DH001): ",
                           order_id, sizeof(order_id))) {
        printf("Da huy thao tac.\n");
        return;
    }
    NutHangDoi *current = system->queue_front;
    while (current && strcmp(current->order_node->order.id, order_id) != 0)
        current = current->next;
    if (!current) {
        printf("Khong tim thay don dang cho co ma %s.\n", order_id);
        return;
    }
    order_node = current->order_node;
    if (!dayVaoNganXep(system, order_node)) {
        puts("Khong du bo nho de huy don.");
        return;
    }
    goDonKhoiHangDoiTheoMa(system, order_id);
    order_node->order.status = STATUS_CANCELED;
    printf("Da huy don %s va dua vao Stack.\n", order_id);
}

static void khoiPhucDonVuaHuy(HeThongDonHang *system) {
    if (!system->canceled_top) {
        puts("Stack khong co don de khoi phuc.");
        return;
    }
    NutDonHang *order_node = system->canceled_top->order_node;
    if (!themVaoHangDoi(system, order_node)) {
        puts("Khong du bo nho de dua don tro lai Queue.");
        return;
    }
    layRaKhoiNganXep(system);
    order_node->order.status = STATUS_PENDING;
    printf("Da khoi phuc don %s va dua lai vao Queue.\n",
           order_node->order.id);
}

/* ==================== BUBBLE SORT ==================== */

static int canDoiCho(const DonHang *left, const DonHang *right, int mode) {
    if (mode == 1 && left->total != right->total) {
        return left->total > right->total;
    }
    if (mode == 2 && left->total != right->total) {
        return left->total < right->total;
    }
    if (mode == 3 && strcmp(left->placed_at, right->placed_at) != 0) {
        return strcmp(left->placed_at, right->placed_at) > 0;
    }
    if (mode == 4 && strcmp(left->placed_at, right->placed_at) != 0) {
        return strcmp(left->placed_at, right->placed_at) < 0;
    }
    return strcmp(left->id, right->id) > 0;
}

static void sapXepNoiBotVaHienThi(HeThongDonHang *system) {
    NutDonHang *sorted = NULL;
    int mode;
    if (!system->orders) {
        printf("Danh sach dang rong.\n");
        return;
    }

    printf("\n1. Tong tien tang dan\n");
    printf("2. Tong tien giam dan\n");
    printf("3. Thoi gian tang dan\n");
    printf("4. Thoi gian giam dan\n");
    printf("B. Quay lai menu truoc (hoac 0)\n");
    mode = docSoNguyen("Chon cach sap xep: ", 0, 4);
    if (mode <= 0) {
        return;
    }

    /* Doi lien ket hai nut ke nhau, giu dia chi don cho Queue va Stack. Queue và Stack đang trỏ tới các nút này. Nếu chép dữ liệu qua lại giữa các nút thì "đơn DH001" có thể bị chuyển sang nút khác, còn Queue vẫn trỏ vào nút cũ và sẽ trỏ nhầm đơn.Đổi liên kết thì nút giữ nguyên địa chỉ, nên Queue và Stack không bị ảnh hưởng.*/
    int swapped;
    do {
        NutDonHang **link = &system->orders;
        swapped = 0;// đầu mỗi lượt: giả sử chưa đổi gì
        while ((*link)->next != sorted) {
            NutDonHang *left = *link;
            NutDonHang *right = left->next;
            if (canDoiCho(&left->order, &right->order, mode)) {
                left->next = right->next; // left nối tới X
                right->next = left;// right nối tới left
                *link = right;// ô trước đó giờ trỏ vào right
                swapped = 1;// có đổi chỗ → ghi nhớ
            }
            link = &(*link)->next;
        }
        sorted = *link;
    } while (swapped && system->orders != sorted);// lượt vừa rồi có đổi thì chạy thêm lượt nữa

    puts("KET QUA BUBBLE SORT");
    hienThiDanhSachLienKet(system);
}

static void giaiPhongHeThong(HeThongDonHang *system) {
    NutHangDoi *queue_current = system->queue_front;
    NutNganXep *stack_current = system->canceled_top;
    NutDonHang *order_current = system->orders;

    while (queue_current != NULL) {
        NutHangDoi *next = queue_current->next;// lưu nút sau TRƯỚC
        free(queue_current);// rồi mới giải phóng nút này
        queue_current = next;
    }
    while (stack_current != NULL) {
        NutNganXep *next = stack_current->next;
        free(stack_current);
        stack_current = next;
    }
    while (order_current != NULL) {
        NutDonHang *next = order_current->next;
        free(order_current);
        order_current = next;
    }
}

static void inMenuChinh(void) {
    printf("\n================ QUAN LY DON HANG ================\n");
    printf("1. Quan ly Queue don hang\n");
    printf("2. Quan ly Stack don huy\n");
    printf("3. Danh sach lien ket\n");
    printf("4. Sap xep Bubble Sort\n");
    printf("B. Hien lai menu chinh\n");
    printf("0. Thoat\n");
    printf("=================================================\n");
}

static void chayMenuHangDoi(HeThongDonHang *system) {
    int choice;

    do {
        printf("\n=============== QUEUE DON HANG ===============\n");
        printf("1. Tao don hang\n");
        printf("2. Xu ly don tiep theo (FIFO)\n");
        printf("3. Huy don dang cho (dua vao Stack)\n");
        printf("4. Xem Queue dang cho xu ly\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 4);
        if (choice < 0) {
            choice = 0;
        }

        switch (choice) {
            case 1: taoDonHang(system); break;
            case 2: xuLyDonTiepTheo(system); break;
            case 3: huyDonDangCho(system); break;
            case 4: hienThiHangDoi(system); break;
            default: break;
        }
    } while (choice != 0);
}

static void chayMenuNganXep(HeThongDonHang *system) {
    int choice;

    do {
        printf("\n=============== STACK DON HUY ================\n");
        printf("1. Khoi phuc don vua huy\n");
        printf("2. Xem Stack don da huy\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 2);
        if (choice < 0) {
            choice = 0;
        }

        switch (choice) {
            case 1: khoiPhucDonVuaHuy(system); break;
            case 2: hienThiNganXep(system); break;
            default: break;
        }
    } while (choice != 0);
}

static void traCuuDonHang(const HeThongDonHang *system) {
    char id[MAX_ID];
    if (!docChuoiKhongRong("Nhap ma don can tra: ", id, sizeof(id))) return;
    for (const NutDonHang *p = system->orders; p; p = p->next) {
        if (strcmp(id, p->order.id) == 0) {
            inTieuDeBang();
            inMotDon(&p->order);
            return;
        }
    }
    printf("Khong tim thay don %s.\n", id);
}

static void timDonLonNhat(const HeThongDonHang *system) {
    if (!system->orders) {
        puts("Danh sach dang rong.");
        return;
    }
    long long max = system->orders->order.total;
    for (const NutDonHang *p = system->orders->next; p; p = p->next) { // làm gì đó với p->order
        if (p->order.total > max) max = p->order.total;
    }
    inTieuDeBang();
    for (const NutDonHang *p = system->orders; p; p = p->next) { // làm gì đó với p->order
        if (p->order.total == max) inMotDon(&p->order);
    }
}

static void thongKeDoanhThu(const HeThongDonHang *system) {
    /* Doanh thu chi tinh tong tien cua cac don da xu ly. */
    long long sum = 0;
    puts("Doanh thu chi tinh cac don DA_XU_LY.");
    for (const NutDonHang *p = system->orders; p; p = p->next) { // làm gì đó với p->order
        if (p->order.status == STATUS_PROCESSED) {
            if (p->order.total > LLONG_MAX - sum) {
                puts("Tong doanh thu vuot gioi han bieu dien.");
                return;
            }
            sum += p->order.total;
        }
    }
    printf("Doanh thu: %lld\n", sum);
}

static void chayMenuDanhSachLienKet(HeThongDonHang *system) {
    int choice;

    do {
        printf("\n============= DANH SACH LIEN KET =============\n");
        printf("1. Xem danh sach don hang\n");

        puts("2. Tra cuu theo ma\n3. Don co tong tien lon nhat\n4. Thong ke doanh thu");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 4);
        if (choice < 0) {
            choice = 0;
        }
        if (choice == 1) {
            hienThiDanhSachLienKet(system);
        } else if (choice == 2) {
            traCuuDonHang(system);
        } else if (choice == 3) {
            timDonLonNhat(system);
        } else if (choice == 4) {
            thongKeDoanhThu(system);
        }
    } while (choice != 0);
}

static void chayMenuSapXep(HeThongDonHang *system) {
    int choice;

    do {
        printf("\n=============== BUBBLE SORT ==================\n");
        printf("1. Sap xep danh sach\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 1);
        if (choice < 0) {
            choice = 0;
        }
        if (choice == 1) {
            sapXepNoiBotVaHienThi(system);
        }
    } while (choice != 0);
}

int main(void) {
    HeThongDonHang system = {0};
    int choice;

    system.next_order_number = 1;
    printf("HE THONG QUAN LY VA XU LY DON HANG\n");
    if (!khoiTaoDuLieuMau(&system)) {
        puts("Khong du bo nho de tao du lieu mau.");
        giaiPhongHeThong(&system);
        return EXIT_FAILURE;
    }

    do {
        inMenuChinh();
        choice = docSoNguyen("Chon muc: ", 0, 4);

        switch (choice) {
            case 1: chayMenuHangDoi(&system); break;
            case 2: chayMenuNganXep(&system); break;
            case 3: chayMenuDanhSachLienKet(&system); break;
            case 4: chayMenuSapXep(&system); break;
            case 0:
                printf("Ket thuc chuong trinh.\n");
                break;
            default:
                break;
        }
    } while (choice != 0);

    giaiPhongHeThong(&system);
    return 0;
}
