/*
 * DAY 14 - MỘT FILE DUY NHẤT
 * Tên file: day14_all_in_one.c
 * Mức độ: trung bình khá. Phần học ở đầu; bài tập và kiểm tra ở dưới.
 * Từ thư mục embedded có thể chạy:
 *     gcc -std=c11 -Wall -Wextra -Wpedantic -g exercises/day14_all_in_one.c -o exercises/day14.exe
 *     .\exercises\day14.exe
 *
 * # Day 14 Chống dội nút nhấn và phát hiện nhấn giữ
 *
 * Bạn sẽ xây dựng một nút điều khiển có ba khả năng: xác nhận thao tác nhấn hoặc thả sau khi tín hiệu ổn định, phát hiện nhấn giữ đúng một lần, và đảo LED đúng một lần mỗi lần nhấn. 
 * Tất cả chạy bằng các lần kiểm tra ngắn, không dừng chương trình chờ nút.
 *
 * Bài này nối tiếp phép tính thời gian unsigned của Day 13. Phần mới là cách một struct ghi nhớ diễn biến qua nhiều lần gọi hàm. Đọc phần học trước, tự điền bảng diễn biến, rồi mới mở các vùng TODO trong file C.
 *
 * ## Vì sao một lần nhấn có thể bị đếm nhiều lần
 *
 * Khi nút cơ khí đóng hoặc mở, tiếp điểm có thể chạm rồi tách nhiều lần trước khi ổn định. MCU có thể đọc những lần đổi mức đó thành nhiều xung, dù người dùng chỉ thao tác một lần. Đây là hiện tượng dội tiếp điểm, hay contact bounce. 
 * Debouncing là lọc các biến đổi ngắn để chỉ xác nhận trạng thái đủ ổn định. [Microchip AN2805 phần Background](https://onlinedocs.microchip.com/oxy/GUID-7FD12F93-9B28-4EF0-B36F-3A147484BEA1-en-US-3/GUID-5B5C8194-1C66-43F0-A557-ADC76635525B.html).
 *
 * Giả sử đã chuyển mức điện thành bool: `true` nghĩa là nhấn. Một lần nhấn có thể cho chuỗi quan sát:
 *
 * ```text
 * Thời gian ms:   0    5    8   12   21   22   40
 * Đang nhấn:      0    1    0    1    1    1    1
 * ```
 *
 * Nếu cứ thấy `true` là đảo LED, LED sẽ bị đảo liên tục trong lúc bạn giữ nút. Nếu chỉ phát hiện cạnh từ 0 sang 1 mà chưa chống dội, các mốc 5 và 12 vẫn có thể bị tính thành hai lần nhấn. Ta cần cả chống dội lẫn sự kiện chuyển trạng thái.
 *
 * Trong các ví dụ, khoảng chống dội là 10 ms để dễ tính tay. Đây là cấu hình của bài tập, không phải giá trị đúng cho mọi nút. Khi làm phần cứng, cần chọn theo tín hiệu quan sát được và độ trễ chấp nhận được của ứng dụng.
 *
 * ## Từ mức điện GPIO tới ý nghĩa đang nhấn
 *
 * GPIO trả về mức điện 0 hoặc 1. Ý nghĩa của mức đó phụ thuộc cách mắc nút.
 *
 * | Cấu hình bài tập | Khi nhấn | Khi thả | active_low |
 * | --- | --- | --- | --- |
 * | Nút nối xuống GND, chân có điện trở kéo lên | 0 | 1 | true |
 * | Nút nối lên nguồn, chân có điện trở kéo xuống | 1 | 0 | false |
 *
 * `active_low` mô tả cấu hình dây, không mô tả nút hiện đang nhấn hay thả. Trong bài 1, `gpio` chứa 32 chân giả lập, còn `pin` chọn một chân từ 0 đến 31. Bạn phải tách đúng bit của chân đó, rồi đổi mức điện thành bool `pressed`. Các bit của chân khác không được ảnh hưởng kết quả.
 *
 * Ví dụ: `gpio = 0x00000008`, `pin = 3` thì bit đang xét bằng 1. Với active-low, nút đang thả; với active-high, nút đang nhấn. Cùng một thanh ghi nhưng chọn `pin = 0` thì bit đang xét bằng 0.
 *
 * Ở chân 31, mặt nạ cần dùng giá trị unsigned 32-bit. Không dùng phép dịch số signed vào bit dấu. Phải kiểm tra `pin` trước khi tạo mặt nạ: dịch 32 bit trên một giá trị 32-bit là không hợp lệ.
 *
 * ## Ba giá trị phải phân biệt trong bộ chống dội
 *
 * 1. `raw_pressed`: quan sát mới nhất truyền vào hàm, có thể còn dội.
 * 2. `candidate_pressed`: trạng thái đang được theo dõi để xem có giữ ổn định không.
 * 3. `stable_pressed`: trạng thái đã xác nhận, ứng dụng được phép sử dụng.
 *
 * Ví dụ nút đã xác nhận là thả. Bạn vừa thấy raw chuyển thành nhấn. Candidate đổi sang nhấn, nhưng stable vẫn là thả: ta mới thấy một quan sát, chưa có đủ thời gian xác nhận.
 *
 * Struct `Debouncer` ghi nhớ những thông tin sau giữa các lần gọi:
 *
 * | Trường | Ý nghĩa | Khi nào thay đổi |
 * | --- | --- | --- |
 * | stable_pressed | Trạng thái đã xác nhận | Khi trạng thái mới đủ ổn định |
 * | candidate_pressed | Trạng thái quan sát gần nhất | Khi raw khác candidate cũ |
 * | candidate_since | Mốc bắt đầu theo dõi candidate hiện tại | Cùng lúc candidate thay đổi |
 * | debounce_ms | Thời gian cần quan sát không đổi | Chỉ khi khởi tạo hoặc cấu hình lại |
 *
 * `debounce_init` nhận trạng thái ban đầu đã biết. Nó phải khởi tạo cả stable và candidate bằng trạng thái đó; không tạo sự kiện nhấn hoặc thả khi khởi tạo. Trong bài này, `debounce_ms` và `hold_ms` phải nằm trong 1..INT32_MAX. Giá trị 0 bị từ chối theo hợp đồng riêng của bài, khác timeout tức thời ở Day 13.
 *
 * ## Theo dõi một lần nhấn qua từng mốc
 *
 * Khởi tạo ở 0 ms, trạng thái thả, chống dội 10 ms. Bảng dưới mô tả kết quả sau mỗi lần gọi `debounce_update`:
 *
 * | now | raw | candidate | candidate_since | stable | Sự kiện |
 * | --- | --- | --- | --- | --- | --- |
 * | 0 | thả | thả | 0 | thả | NONE |
 * | 5 | nhấn | nhấn | 5 | thả | NONE |
 * | 8 | thả | thả | 8 | thả | NONE |
 * | 12 | nhấn | nhấn | 12 | thả | NONE |
 * | 21 | nhấn | nhấn | 12 | thả | NONE |
 * | 22 | nhấn | nhấn | 12 | nhấn | PRESSED |
 * | 40 | nhấn | nhấn | 12 | nhấn | NONE |
 *
 * Tại 8 ms, raw đổi lại thành thả nên lần chờ xác nhận nhấn bắt đầu ở 5 ms không còn hiệu lực. Tại 12 ms, ta bắt đầu theo dõi một candidate nhấn mới. Đến 21 ms, candidate này mới được quan sát không đổi trong 9 ms nên chưa xác nhận. Đến 22 ms là đủ 10 ms, stable mới đổi sang nhấn.
 *
 * Tại 40 ms, nút vẫn đang nhấn nhưng không có sự kiện nhấn mới. Đây là khác biệt giữa **trạng thái** và **sự kiện**: trạng thái có thể giữ `true` rất lâu, sự kiện chỉ xuất hiện tại lần xác nhận chuyển trạng thái.
 *
 * Khi thả, áp dụng cùng cơ chế: candidate đổi sang thả, chờ đủ thời gian quan sát không đổi, rồi phát `BUTTON_RELEASED`. Dội khi thả cũng phải được xử lý.
 *
 * Nếu mỗi lần thấy raw là nhấn bạn lại đặt `candidate_since = now`, mốc chờ sẽ bị đẩy đi liên tục và stable có thể không bao giờ đổi. Nếu đổi stable ngay lúc raw đổi, bạn chưa chống dội mà mới chỉ sao chép đầu vào.
 *
 * Trong polling, ta chỉ biết các quan sát ở những lần gọi hàm; không thể biết các xung xảy ra hoàn toàn giữa hai lần gọi. Ví dụ cập nhật mỗi 1 ms là một lựa chọn mô phỏng, không bắt buộc trong test. Kiểm tra muộn thì xác nhận muộn; không sửa lại thời gian thành một mốc mà chương trình chưa thực sự quan sát.
 *
 * ## Vì sao không dùng delay để chờ nút ổn định
 *
 * Một lần gọi hàm chỉ nhận raw và now, cập nhật bộ nhớ cần thiết, rồi trả về. Vòng lặp chính sau đó có thể xử lý UART, cảm biến hoặc AI trước khi kiểm tra nút lần tiếp theo. Nếu dùng delay ngay trong bộ chống dội, những công việc đó bị trì hoãn trong luồng đang chạy.
 *
 * Mỗi lần gọi phải dùng lại cùng đối tượng `Debouncer`. Tạo lại struct hoặc gọi init trong mỗi lần Poll sẽ xóa candidate và mốc thời gian đang chờ. Giống Day 13, now là thời gian hiện tại được truyền vào, không phải số bạn tự tăng trong hàm xử lý.
 *
 * File C cung cấp sẵn `day14_elapsed` để tái sử dụng kiến thức unsigned. Hãy dùng nó để kiểm tra khoảng đã qua, kể cả qua tick quay vòng. Khoảng thực từ mốc đang lưu đến now phải nhỏ hơn 2^32 ms; các lần gọi đi theo thời gian thực không giảm, dù nhãn uint32_t có thể quay về 0.
 *
 * ## Nhấn giữ là một bộ trạng thái khác
 *
 * Bộ chống dội trả lời “đã xác nhận nhấn hoặc thả chưa?”. `HoldTracker` trả lời “lần nhấn đã xác nhận này đã kéo dài đủ lâu chưa?”. Vì thế đầu vào bài 3 là `stable_pressed`, không phải raw GPIO và cũng không phải `ButtonEvent`.
 *
 * Giả sử lần đầu thấy stable là nhấn tại 22 ms, ngưỡng giữ là 30 ms:
 *
 * | now | stable | tracking | pressed_at | emitted | Kết quả nhấn giữ |
 * | --- | --- | --- | --- | --- | --- |
 * | 22 | nhấn | true | 22 | false | false |
 * | 51 | nhấn | true | 22 | false | false |
 * | 52 | nhấn | true | 22 | true | true |
 * | 60 | nhấn | true | 22 | true | false |
 * | 80 | thả | false | không còn dùng | false | false |
 *
 * `tracking` cho biết đã bắt đầu theo dõi lần nhấn hiện tại. `emitted` ghi nhớ lần nhấn này đã được báo nhấn giữ hay chưa. Nếu chỉ xét thời gian mà không nhớ emitted, bạn sẽ báo liên tục sau khi vượt ngưỡng.
 *
 * Thời gian giữ bắt đầu khi chương trình quan sát trạng thái nhấn đã xác nhận, không bắt đầu từ lần dội đầu tiên. Khi thả đã được xác nhận, xóa tracking và emitted để lần nhấn sau có thể tạo sự kiện mới. Nếu đang theo dõi thì không đặt lại pressed_at sau mỗi Poll.
 *
 * Trong bài 3, đầu vào stable là thả được xử lý như thả ngay, không phát bổ sung sự kiện nhấn giữ ở lần gọi đó. Chỉ một lần gọi còn thấy stable là nhấn và đủ hạn mới được phát. Quy ước này giúp bạn biết kết quả khi các lần gọi thưa nhau; chương trình không tự suy diễn những sự kiện chưa quan sát.
 *
 * ## Kết nối các struct trong bài cuối
 *
 * ```c
 * typedef struct {
 *     Debouncer button;
 *     HoldTracker hold;
 *     uint8_t pin;
 *     bool active_low;
 *     bool led_on;
 * } Panel;
 * ```
 *
 * `Panel` giữ trạng thái toàn hệ thống. `PanelEvents` là giá trị trả về của một lần kiểm tra:
 *
 * ```c
 * typedef struct {
 *     ButtonEvent edge;
 *     bool long_press;
 *     bool led_on;
 * } PanelEvents;
 * ```
 *
 * Ở đây `edge` là enum có ba khả năng NONE/PRESSED/RELEASED; không phải số mili giây. `long_press` chỉ là sự kiện mới của lần gọi hiện tại. `led_on` là trạng thái hiện tại, nên có thể vẫn true khi hai trường sự kiện đều không có gì mới.
 *
 * Đây là ví dụ riêng về cách dùng ngôn ngữ C, không phải lời giải panel:
 *
 * ```c
 * bool pressed = false;
 * bool valid = button_decode(gpio_snapshot, pin_number, active_low, &pressed);
 * ```
 *
 * Giá trị trả về `valid` cho biết phép giải mã hợp lệ không. Ý nghĩa “nút có đang nhấn không” nằm trong biến pressed. Hai bool này trả lời hai câu hỏi khác nhau: nút đang thả vẫn có thể được đọc thành công.
 *
 * Với `Panel *panel`, biểu thức `panel->button` là một struct. Hàm cần `Debouncer *` thì nhận địa chỉ của nó: `&panel->button`. `&panel->hold` cũng là địa chỉ của HoldTracker. 
 * Không cần thêm dấu & cho mọi tham số; hãy đối chiếu kiểu khai báo của từng hàm.
 *
 * Trong bài cuối, giải mã GPIO trước, cập nhật chống dội, rồi kiểm tra nhấn giữ bằng stable mới nhất. Việc kiểm tra giữ vẫn cần diễn ra khi không có cạnh mới: trong bảng trên, lúc 52 ms không có PRESSED mới nhưng có long_press.
 *
 * LED chỉ đảo khi có sự kiện PRESSED. Giữ nút không đảo liên tục; RELEASED hoặc long_press không đảo LED. Kết quả trả về chứa sự kiện của lần gọi và trạng thái LED sau xử lý. Kiểm tra con trỏ NULL trước khi truy cập các trường của panel.
 *
 * ## Bốn bài tập và cách tự kiểm tra
 *
 * | Bài | Phần tự viết | Thử thách chính |
 * | --- | --- | --- |
 * | 1 | button_decode | Tách đúng bit, active-low/high, chân 31 và đầu vào lỗi |
 * | 2 | debounce_init và debounce_update | Phân biệt raw/candidate/stable, chờ đủ hạn, không báo trùng |
 * | 3 | hold_update | Nhớ một lần nhấn, phát một lần, reset khi thả, tick quay vòng |
 * | 4 | panel_poll | Ghép ba phần, gọi theo đúng thứ tự, trả struct và đảo LED đúng lúc |
 *
 * Buổi đầu: dành khoảng 20 phút đọc và tính tay bảng, 35 phút làm bài 1-2, 5 phút ghi lỗi. Buổi tiếp theo: dành 10 phút nhắc lại trạng thái, 40 phút làm bài 3-4, 10 phút kiểm tra. 
 * Nếu cần thêm thời gian debug, tiếp tục cùng bài thay vì bỏ qua một lỗi chưa hiểu.
 *
 * Trước khi chạy, tự dự đoán ba tình huống: candidate đổi liên tục chưa đủ hạn; giữ nguyên nút sau khi đã báo PRESSED; nhấn lại sau khi đã thả. 
 * Tự thêm một test nhấn rồi thả quá ngắn nên không được xác nhận. Thêm một test nhấn giữ muộn qua điểm tick quay vòng.
 *
 * Tất cả kiến thức, bài tập và bộ kiểm tra nằm trong file day14_all_in_one.c.
 * Chỉ sửa các vùng TODO. Không cần file .h bên ngoài và không có lời giải mẫu.
 * Nếu copy sang thư mục học khác, lưu đúng tên day14_all_in_one.c.
 *
 * Biên dịch và chạy trong thư mục chứa file:
 *
 *     gcc -std=c11 -Wall -Wextra -Wpedantic -g day14_all_in_one.c -o day14.exe
 *     .\day14.exe
 *
 * Lưu file trước khi biên dịch. Bỏ chọn đoạn code/chữ trước khi dùng Code Runner.
 * Biên dịch thành công rồi mới chạy exe. Bản gốc còn TODO nên FAIL là bình thường.
 *
 * Mỗi bài chỉ in một dòng PASS/FAIL. Nếu FAIL, dòng ngay phía trên cho biết tình huống đầu tiên sai của bài đó. 
 * `checks line` chỉ vị trí kiểm tra trong file này, không khẳng định đó là nơi lời giải của bạn sai. Bài 4 phụ thuộc ba bài trước; hãy xử lý lỗi từ bài 1 trở đi.
 *
 * ## Câu hỏi khi nộp bài
 *
 * 1. Vì sao candidate và stable không nên là cùng một biến?
 * 2. Vì sao không cập nhật candidate_since ở mọi lần gọi?
 * 3. Nút vẫn đang nhấn nhưng edge=NONE có hợp lệ không?
 * 4. Vì sao cần gọi hold_update cả khi không có cạnh mới?
 * 5. Bạn đã thêm test nào, và nó bắt được lỗi gì?
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#define BUTTON_MAX_MS ((uint32_t)INT32_MAX)

typedef enum {
    BUTTON_NONE = 0,
    BUTTON_PRESSED,
    BUTTON_RELEASED
} ButtonEvent;

typedef struct {
    bool stable_pressed;       /* Trạng thái nhấn đã được xác nhận. */
    bool candidate_pressed;    /* Trạng thái mới nhất quan sát được. */
    uint32_t candidate_since;  /* Mốc trạng thái quan sát đổi lần gần nhất. */
    uint32_t debounce_ms;      /* Khoảng ổn định cần đạt; 1..BUTTON_MAX_MS. */
} Debouncer;

typedef struct {
    uint32_t pressed_at;       /* Mốc lần đầu quan sát trạng thái đã nhấn. */
    uint32_t hold_ms;          /* Ngưỡng nhấn giữ; 1..BUTTON_MAX_MS. */
    bool tracking;            /* Đang theo dõi một lần nhấn. */
    bool emitted;             /* Đã báo nhấn giữ cho lần nhấn này. */
} HoldTracker;

typedef struct {
    Debouncer button;
    HoldTracker hold;
    uint8_t pin;
    bool active_low;
    bool led_on;
} Panel;

typedef struct {
    ButtonEvent edge;         /* NONE, PRESSED hoặc RELEASED của lần Poll này. */
    bool long_press;          /* Sự kiện nhấn giữ mới xuất hiện. */
    bool led_on;              /* Trạng thái LED sau khi xử lý. */
} PanelEvents;

/* Kiến thức Day 13 được cung cấp để tập trung vào trạng thái mới. */
static inline bool day14_elapsed(uint32_t since, uint32_t now, uint32_t wait)
{
    return (uint32_t)(now - since) >= wait;
}

/* BÀI 1 - ĐỌC MỘT CHÂN GPIO, CHUẨN HÓA THÀNH "ĐANG NHẤN".
 * gpio là ảnh chụp thanh ghi 32-bit; chỉ bit pin có ý nghĩa cho nút này.
 * active_low=true: bit 0 nghĩa là nhấn. false: bit 1 nghĩa là nhấn.
 * Hợp lệ: ghi bool vào *pressed, trả true. Không sửa gpio.
 * pressed=NULL hoặc pin>31: trả false, không ghi đầu ra.
 * Chú ý bit 31; các bit khác không được ảnh hưởng kết quả.
 */
bool button_decode(uint32_t gpio, uint8_t pin, bool active_low, bool *pressed)
{
    /* TODO 1 */
    if( pressed == NULL || pin > 31 ) return false;
    if( active_low == true){
        if(( gpio & (  1U << pin) ) == 0){
            *pressed = true;
            return true;
        } else { 
            *pressed = false;
            return true;
        }
    } else {
        if((gpio & (  1U << pin) ) != 0 ) {
            *pressed = true;
            return true;
        } else { 
            *pressed = false;
            return true;
        }
    }
}

/* BÀI 2A - KHỞI TẠO BỘ CHỐNG DỘI.
 * Gán stable/candidate bằng initial_pressed, candidate_since=now,
 * lưu debounce_ms. Khởi tạo không phát sự kiện.
 * button=NULL, debounce_ms=0 hoặc >BUTTON_MAX_MS: false, không sửa button.
 * Hợp lệ: khởi tạo đầy đủ bốn trường, trả true.
 */
bool debounce_init(Debouncer *button, bool initial_pressed,
                   uint32_t now, uint32_t debounce_ms)
{
    /* TODO 2A */
    if( button == NULL || debounce_ms == 0 || debounce_ms > BUTTON_MAX_MS ) return false;
    button->candidate_pressed = initial_pressed;
    button->stable_pressed = initial_pressed;
    button->candidate_since = now;
    button->debounce_ms = debounce_ms;
    return true;
}

/* BÀI 2B - XÁC NHẬN TRẠNG THÁI ỔN ĐỊNH VÀ PHÁT SỰ KIỆN.
 * raw_pressed đã là bool có ý nghĩa "nhấn", không phải mức điện GPIO.
 * Mỗi khi raw khác candidate, ghi nhận candidate mới và mốc now.
 * Khi raw giữ nguyên, không dời candidate_since sang now.
 * Chỉ đổi stable khi candidate khác stable và đã được quan sát không đổi
 * đủ debounce_ms. Đổi sang nhấn -> PRESSED; sang thả -> RELEASED.
 * Chưa đủ hạn/không đổi stable -> NONE. Không báo lặp khi giữ nguyên nút.
 * button=NULL hoặc debounce_ms không hợp lệ: NONE, không sửa trạng thái.
 * Caller đã khởi tạo button. Không sửa debounce_ms, không chờ/delay.
 */
ButtonEvent debounce_update(Debouncer *button, bool raw_pressed, uint32_t now)
{
    /* TODO 2B */
    if( button == NULL || button->debounce_ms == 0 || button->debounce_ms > BUTTON_MAX_MS) return BUTTON_NONE;
    if( raw_pressed != button->candidate_pressed ){
        button->candidate_pressed = raw_pressed;
        button->candidate_since = now; 
    } else {
    if( button->stable_pressed != button->candidate_pressed){
        if( button->candidate_since > now ){
            if( ((uint32_t)now - (uint32_t)button->candidate_since) >= button->debounce_ms ){
                if(button->stable_pressed == false ) {button->stable_pressed = true;
                    return BUTTON_PRESSED;
                }
                else {button->stable_pressed = false;
                    return BUTTON_RELEASED;
            }} 
        } else {
            if( (now - button->candidate_since) >= button->debounce_ms ){
                if(button->stable_pressed == false ) {button->stable_pressed = true;
                    return BUTTON_PRESSED;
                } else {button->stable_pressed = false;
                    return BUTTON_RELEASED;
            }} 
        }
    }
    }
    return BUTTON_NONE;
}

/* BÀI 3 - PHÁT HIỆN NHẤN GIỮ MỘT LẦN.
 * Nhận stable_pressed từ bộ chống dội, không nhận raw GPIO.
 * Lần đầu thấy stable_pressed=true: bắt đầu theo dõi tại now.
 * Còn nhấn và đủ hold_ms: trả true đúng một lần trong lần nhấn đó.
 * Nhấn lâu thêm: false. Đã thả: xóa tracking/emitted, trả false.
 * Khi tracking=false, pressed_at cũ không có ý nghĩa, không cần xóa nó.
 * NULL hoặc hold_ms=0/>BUTTON_MAX_MS: false, không sửa trạng thái.
 * Không sửa hold_ms. Khởi tạo ban đầu: tracking=false, emitted=false.
 */
bool hold_update(HoldTracker *hold, bool stable_pressed, uint32_t now)
{
    /* TODO 3 */
    if( hold == NULL || hold->hold_ms == 0 || hold->hold_ms > BUTTON_MAX_MS ) return false;
    uint32_t time = 0;
    if( stable_pressed == true ){
        if( hold->tracking == false ){
            hold->pressed_at = now;
            hold->tracking = true;
        } else {
        if( now > hold->pressed_at ) {
        time = now - hold->pressed_at;
    } else {
        time = (uint32_t)now - (uint32_t)hold->pressed_at;
    }
        if( time < hold->hold_ms ) return false;
        else {
            if( hold->emitted == true ) return false;
            else {
                hold->emitted = true;
                return true;
            }
        }
    } } else {
        hold->tracking = false;
        hold->emitted = false;
    }
    return false;
}

/* BÀI 4 - GHÉP PANEL ĐIỀU KHIỂN.
 * Panel đã được khởi tạo, các khoảng thời gian hợp lệ.
 * Mỗi Poll: dùng button_decode -> debounce_update -> hold_update.
 * hold_update phải được gọi cả khi edge=NONE để theo dõi thời gian giữ.
 * Chỉ đảo led_on khi có BUTTON_PRESSED; RELEASED/long_press không đảo LED.
 * Trả edge, long_press mới và trạng thái LED hiện tại.
 * NULL: trả {NONE,false,false}. Pin không hợp lệ: không sửa panel,
 * trả {NONE,false,led_on hiện tại}. Không tạo lại bộ chống dội mỗi Poll.
 * Không sửa pin/active_low/các khoảng thời gian. Không printf/delay/malloc.
 */
PanelEvents panel_poll(Panel *panel, uint32_t gpio, uint32_t now)
{
    /* TODO 4 */
    if( panel == NULL )  return (PanelEvents){BUTTON_NONE, false, false};
    bool status_pressed = false;
    bool valid =  button_decode(gpio,panel->pin,panel->active_low,&status_pressed);
    if (!valid) {
        return (PanelEvents){BUTTON_NONE, false, panel->led_on};
    }
    ButtonEvent event = debounce_update( &panel->button, status_pressed,now);
    bool state = hold_update(&panel->hold,panel->button.stable_pressed ,now);
    PanelEvents x;
        if( event == BUTTON_PRESSED){
            if( panel->led_on == true) panel->led_on = false;
            else panel->led_on = true;
        }
    x.led_on = panel->led_on;
    x.edge = event;
    x.long_press = state;
    return x;
}

/* BỘ KIỂM TRA - nằm ngay bên dưới, không cần sửa khi làm bài. */
#ifndef DAY14_CHECKS_H
#define DAY14_CHECKS_H

/* Mỗi bài chỉ in PASS/FAIL và tình huống đầu tiên bị lỗi.
 * Đây là bộ kiểm tra cho bài học, không phải lời giải.
 * Thêm test riêng bên dưới nếu muốn, không xóa test đã có.
 */
#define D14_CHECK(label, condition) do { \
    if (!(condition)) { \
        printf("  Check failed: %s (checks line %d)\n", label, __LINE__); \
        return false; \
    } \
} while (0)

static unsigned int day14_report(const char *name, bool ok)
{
    printf("Exercise %s: [%s]\n", name, ok ? "PASS" : "FAIL");
    return ok ? 1U : 0U;
}

static bool day14_test_decode(void)
{
    bool pressed = false;
    D14_CHECK("active-low pin 3, other bits high",
        button_decode(UINT32_MAX ^ (UINT32_C(1) << 3), 3U, true, &pressed) && pressed);
    D14_CHECK("active-low released",
        button_decode(UINT32_MAX, 3U, true, &pressed) && !pressed);
    D14_CHECK("active-high bit 31",
        button_decode(UINT32_C(1) << 31, 31U, false, &pressed) && pressed);
    D14_CHECK("ignore unrelated bit",
        button_decode(UINT32_C(1) << 3, 0U, false, &pressed) && !pressed);
    pressed = true;
    D14_CHECK("invalid pin preserves output",
        !button_decode(0U, 32U, true, &pressed) && pressed);
    D14_CHECK("NULL output", !button_decode(0U, 0U, true, NULL));
    return true;
}

static bool day14_test_debounce(void)
{
    Debouncer b = {true, true, 77U, 8U};
    D14_CHECK("initialize all four fields", debounce_init(&b, false, 100U, 10U) &&
        !b.stable_pressed && !b.candidate_pressed &&
        b.candidate_since == 100U && b.debounce_ms == 10U);
    D14_CHECK("reject zero without mutation", !debounce_init(&b, true, 9U, 0U) &&
        !b.stable_pressed && !b.candidate_pressed && b.candidate_since == 100U && b.debounce_ms == 10U);
    D14_CHECK("NULL and excessive duration", !debounce_init(NULL, false, 0U, 1U) &&
        !debounce_init(&b, true, 9U, BUTTON_MAX_MS + 1U));

    const struct { uint32_t now; bool raw; ButtonEvent expected; } trace[] = {
        {101U, true, BUTTON_NONE}, {104U, false, BUTTON_NONE},
        {107U, true, BUTTON_NONE}, {112U, true, BUTTON_NONE},
        {116U, true, BUTTON_NONE}, {117U, true, BUTTON_PRESSED},
        {150U, true, BUTTON_NONE}, {200U, false, BUTTON_NONE},
        {205U, true, BUTTON_NONE}, {208U, false, BUTTON_NONE},
        {217U, false, BUTTON_NONE}, {218U, false, BUTTON_RELEASED},
        {250U, false, BUTTON_NONE}
    };
    for (size_t i = 0U; i < sizeof trace / sizeof trace[0]; ++i) {
        ButtonEvent actual = debounce_update(&b, trace[i].raw, trace[i].now);
        if (actual != trace[i].expected) {
            printf("  Check failed: debounce at %u ms, expected %d, got %d\n",
                (unsigned int)trace[i].now, (int)trace[i].expected, (int)actual);
            return false;
        }
    }
    D14_CHECK("final release state", !b.stable_pressed && b.debounce_ms == 10U &&
        b.candidate_since == 208U);
    b = (Debouncer){false, false, UINT32_MAX - 9U, 10U};
    D14_CHECK("wrap candidate", debounce_update(&b, true, UINT32_MAX - 5U) == BUTTON_NONE);
    D14_CHECK("wrap early", debounce_update(&b, true, 3U) == BUTTON_NONE);
    D14_CHECK("wrap exact", debounce_update(&b, true, 4U) == BUTTON_PRESSED && b.stable_pressed);
    D14_CHECK("NULL update", debounce_update(NULL, true, 1U) == BUTTON_NONE);
    b = (Debouncer){false, false, 20U, 0U};
    D14_CHECK("invalid update preserves state", debounce_update(&b, true, 30U) == BUTTON_NONE &&
        !b.stable_pressed && !b.candidate_pressed && b.candidate_since == 20U);
    return true;
}

static bool day14_test_hold(void)
{
    HoldTracker h = {0U, 100U, false, false};
    D14_CHECK("idle", !hold_update(&h, false, 0U) && !h.tracking);
    D14_CHECK("start", !hold_update(&h, true, 20U) && h.tracking && h.pressed_at == 20U);
    D14_CHECK("early", !hold_update(&h, true, 119U) && h.pressed_at == 20U);
    D14_CHECK("exact threshold", hold_update(&h, true, 120U) && h.emitted);
    D14_CHECK("one event per hold", !hold_update(&h, true, 500U) && h.hold_ms == 100U);
    D14_CHECK("release clears tracking", !hold_update(&h, false, 501U) && !h.tracking && !h.emitted);
    D14_CHECK("second press", !hold_update(&h, true, 600U));
    D14_CHECK("late second threshold", hold_update(&h, true, 725U));
    h = (HoldTracker){0U, 10U, false, false};
    D14_CHECK("wrap start", !hold_update(&h, true, UINT32_MAX - 5U));
    D14_CHECK("wrap threshold", hold_update(&h, true, 4U));
    D14_CHECK("NULL hold", !hold_update(NULL, true, 1U));
    h = (HoldTracker){7U, 0U, true, true};
    D14_CHECK("invalid hold preserves state", !hold_update(&h, false, 8U) &&
        h.pressed_at == 7U && h.tracking && h.emitted);
    return true;
}

static bool day14_test_panel(void)
{
    Panel p = {{false, false, 0U, 10U}, {0U, 30U, false, false}, 2U, true, false};
    const struct {
        uint32_t now, gpio;
        ButtonEvent edge;
        bool long_press, led;
    } trace[] = {
        {0U, 4U, BUTTON_NONE, false, false},
        {5U, 0U, BUTTON_NONE, false, false},
        {8U, 4U, BUTTON_NONE, false, false},
        {12U, 0U, BUTTON_NONE, false, false},
        {21U, 0U, BUTTON_NONE, false, false},
        {22U, 0U, BUTTON_PRESSED, false, true},
        {51U, 0U, BUTTON_NONE, false, true},
        {52U, 0U, BUTTON_NONE, true, true},
        {60U, 0U, BUTTON_NONE, false, true},
        {70U, 4U, BUTTON_NONE, false, true},
        {80U, 4U, BUTTON_RELEASED, false, true},
        {90U, 0U, BUTTON_NONE, false, true},
        {100U, 0U, BUTTON_PRESSED, false, false}
    };
    for (size_t i = 0U; i < sizeof trace / sizeof trace[0]; ++i) {
        PanelEvents e = panel_poll(&p, trace[i].gpio, trace[i].now);
        if (e.edge != trace[i].edge || e.long_press != trace[i].long_press || e.led_on != trace[i].led) {
            printf("  Check failed: panel at %u ms, expected edge/hold/LED=%d/%d/%d, got %d/%d/%d\n",
                (unsigned int)trace[i].now, (int)trace[i].edge, (int)trace[i].long_press, (int)trace[i].led,
                (int)e.edge, (int)e.long_press, (int)e.led_on);
            return false;
        }
    }
    D14_CHECK("configuration preserved", p.pin == 2U && p.active_low &&
        p.button.debounce_ms == 10U && p.hold.hold_ms == 30U);
    p = (Panel){{false, false, 0U, 10U}, {0U, 30U, false, false}, 32U, true, true};
    PanelEvents e = panel_poll(&p, 0U, 100U);
    D14_CHECK("invalid pin preserves panel", e.edge == BUTTON_NONE && !e.long_press &&
        e.led_on && p.led_on && !p.button.candidate_pressed && !p.hold.tracking);
    e = panel_poll(NULL, 0U, 0U);
    D14_CHECK("NULL panel", e.edge == BUTTON_NONE && !e.long_press && !e.led_on);
    return true;
}

#undef D14_CHECK
#endif


int main(void)
{
    unsigned int passed = 0U;
    puts("DAY 14 - 4 EXERCISES");
    passed += day14_report("1 - GPIO decode", day14_test_decode());
    passed += day14_report("2 - Debounce", day14_test_debounce());
    passed += day14_report("3 - Long press", day14_test_hold());
    passed += day14_report("4 - Panel", day14_test_panel());
    printf("Total: %u/4 PASS\n", passed);
    return passed == 4U ? 0 : 1;
}
