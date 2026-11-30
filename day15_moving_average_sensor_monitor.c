/*
 * DAY 15 - TRUNG BÌNH TRƯỢT VÀ QUYẾT ĐỊNH TRÊN LUỒNG CẢM BIẾN
 * Mức: trung bình khá. Một file duy nhất; lời giải để trống.
 * Đọc và nghiên cứu: 20-30 phút. Code và kiểm tra: khoảng 60-90 phút.
 * Có thể chia hai buổi. Phần học giải thích bản chất; đề chỉ nêu hợp đồng.
 * Bạn tự chọn biểu diễn trạng thái và tổ chức thuật toán, không có hướng dẫn
 * từng dòng. Bộ kiểm tra nằm cuối file, chỉ in kết quả bốn bài.
 *
 * TÊN FILE: day15_moving_average_sensor_monitor.c
 * Terminal tại thư mục chứa file:
 *   gcc -std=c11 -Wall -Wextra -Wpedantic -g day15_moving_average_sensor_monitor.c -o day15.exe
 *   .\day15.exe
 * Terminal tại embedded: thêm exercises/ trước tên file nguồn và exe.
 *
 * ========================= PHẦN HỌC =========================
 *
 * 1. CÂU HỎI KỸ THUẬT
 * Một cảm biến đang dao động quanh 100. Có một mẫu bằng 900: đó là xung
 * nhiễu hay sự kiện thật cần giữ lại? Bộ lọc không tự biết câu trả lời.
 * Nếu chỉ nhìn đường tín hiệu đã mượt, bạn có thể bỏ mất thông tin quan trọng.
 * Mục tiêu hôm nay là giải thích được sự đánh đổi trước khi viết code.
 *
 * 2. MẪU, TẦN SỐ LẤY MẪU VÀ CỬA SỔ
 * x[k] là mẫu thứ k; k là chỉ số mẫu, không phải mili giây. Với lấy mẫu đều
 * Fs=100 Hz, hai mẫu cách nhau 10 ms. Cửa sổ N mẫu gần nhất có khoảng cách
 * từ mẫu cũ nhất tới mới nhất là (N-1)/Fs giây.
 * Một lần hàm nhận một khối bốn mẫu không có nghĩa bốn mẫu đo cùng lúc.
 * Nếu tốc độ lấy mẫu không đều, trung bình N mẫu cũng không còn đại diện
 * cho một khoảng thời gian cố định. Bài này giả định mẫu đầu vào cách đều.
 *
 * Với N=3, khi đã đủ mẫu, định nghĩa trung bình trượt nhân quả là:
 *   y[k] = (x[k] + x[k-1] + x[k-2]) / 3.
 * Nhân quả nghĩa là đầu ra hiện tại chỉ dùng mẫu hiện tại và quá khứ.
 * Không có mẫu tương lai. Một mẫu có thể góp mặt trong nhiều cửa sổ liên tiếp.
 * Đây khác cách gom đủ một khối, xử lý rồi bỏ cả khối của Day 12.
 * Nguồn định nghĩa và quan hệ với tích chập:
 * https://www.dspguide.com/ch15/1.htm
 *
 * 3. KHỞI ĐỘNG BỘ LỌC LÀ MỘT LỰA CHỌN THIẾT KẾ
 * Khi mới có một mẫu, chưa thể có đủ ba mẫu quá khứ. Có thể chờ đủ cửa sổ,
 * dùng số mẫu thực có, hoặc giả định dữ liệu quá khứ. Chúng cho kết quả khác.
 * Bài này QUY ĐỊNH dùng số mẫu thực có để tính mean, nhưng ready chỉ true
 * khi đã đủ N mẫu. Không thêm các mẫu 0 giả vào mẫu số.
 *
 * Ví dụ độc lập, N=3, phép chia nguyên bỏ phần lẻ về phía 0:
 *   Mẫu mới | Các mẫu được xét | mean | ready
 *       6   | 6               |  6   | false
 *      12   | 6,12            |  9   | false
 *      18   | 6,12,18         | 12   | true
 *      30   | 12,18,30        | 20   | true
 * Hai kết quả đầu vẫn tính được nhưng chưa được dùng để quyết định cảnh báo.
 * accepted nói về tính hợp lệ của lần nhận; ready nói về độ đầy cửa sổ.
 * Đừng dùng một bool để đại diện cả hai ý nghĩa đó.
 *
 * 4. GIẢM NHIỄU CÓ ĐIỀU KIỆN, KHÔNG CÓ PHÉP MÀU
 * Trung bình có thể giảm dao động ngẫu nhiên nhưng làm biến đổi cạnh nhanh.
 * Với nhiễu có trung bình 0, độc lập, cùng phương sai, độ lệch chuẩn của
 * trung bình giảm theo căn bậc hai số mẫu. Không suy rộng kết quả đó cho
 * nhiễu tương quan hoặc sai lệch cố định của cảm biến.
 * Nguồn và đồ thị để đọc thêm:
 * https://www.dspguide.com/ch15/2.htm
 *
 * Tự thử bằng tay, sau khi cửa sổ N=4 đã đầy số 0:
 * - Đưa một mẫu 400, rồi tiếp tục số 0. Tính bốn đầu ra kế tiếp và giải thích
 *   vì sao một xung ở đầu vào có thể ảnh hưởng nhiều đầu ra.
 * - Đổi đầu vào từ toàn 0 sang liên tục 100. Sau bao nhiêu mẫu đầu ra mới
 *   đạt 100? So sánh lúc vượt ngưỡng 30 với lúc vượt ngưỡng 80.
 * Độ trễ phát cảnh báo phụ thuộc dạng tín hiệu, ngưỡng và quy tắc quyết định;
 * không thể chỉ nhìn N rồi gán một độ trễ cảnh báo cố định cho mọi tình huống.
 *
 * Moving average cũng không phải công cụ tách mọi dải tần. Nó có đáp ứng
 * tần số không phẳng và khả năng loại dải không mong muốn có giới hạn.
 * Nguồn đọc sâu về đáp ứng tần số:
 * https://www.dspguide.com/ch15/3.htm
 * Câu hỏi nghiên cứu: nếu tính toán bằng số thực và đã đủ cửa sổ,
 * N=4 xử lý tín hiệu lặp 10,-10,10,-10 như thế nào? Thế còn 10,10,10,10?
 * Điều đó nói gì về loại thông tin được giữ và loại có thể bị mất?
 *
 * 5. SỐ HỌC LÀ MỘT PHẦN CỦA THUẬT TOÁN
 * Mẫu int16_t nằm trong [-32768,32767]. Hãy tự tính tổng lớn nhất/nhỏ nhất
 * của 32 mẫu trước khi chọn kiểu cho tổng. Giá trị đầu ra vừa int16_t không
 * có nghĩa mọi kết quả trung gian cũng vừa int16_t.
 * Phép chia nguyên signed trong C bỏ phần lẻ về phía 0: -5/2 bằng -2.
 * Nó không phải làm tròn xuống và cũng không phải làm tròn tới gần nhất.
 * Bài này dùng quy tắc đó. Chỉ đánh giá kết quả mean sau phép chia cuối.
 *
 * Kiểm tra cả biểu thức trước khi ép kiểu. Đặc biệt, trộn tổng âm với mẫu số
 * unsigned có thể gây chuyển kiểu ngoài ý muốn, tùy kiểu cụ thể và nền tảng.
 * Chứng minh giới hạn trung gian; không dựa vào việc số lớn tự quay vòng.
 * Với peak_to_peak, hai mẫu ở hai cực int16_t có độ chênh 65535, không vừa
 * int16_t. Đây là lý do độ rộng đầu ra khác với độ rộng một mẫu.
 *
 * 6. GIỮ KẾT QUẢ ĐÚNG KHI CHẠY LÂU
 * Bài 2 yêu cầu thời gian mỗi lần nhận mẫu không tăng theo N: O(1).
 * Init được phép O(N), nhưng không được quét lại cửa sổ trong mỗi Push.
 * Bạn tự thiết kế dữ liệu lưu giữa các lần gọi và giải thích vì sao luôn
 * giữ đúng N mẫu mới nhất. Không có công thức cập nhật sẵn trong đề.
 * Sau khi có thiết kế riêng, có thể đối chiếu nguồn này:
 * https://www.dspguide.com/ch15/5.htm
 * Cách tính lặp lại không biến moving average thành bộ lọc IIR: ảnh hưởng
 * của một mẫu ở đây vẫn chỉ tồn tại hữu hạn trong cửa sổ.
 *
 * Không dùng biến static/toàn cục làm trạng thái chung: hai cảm biến phải
 * chạy độc lập. Chạy đúng bốn mẫu đầu chưa chứng minh vòng đệm đúng sau
 * nhiều lần quay vòng. Khi cấu hình lại, dữ liệu cũ không được rò sang lần mới.
 *
 * 7. CẢNH BÁO CÓ NHỚ TRẠNG THÁI
 * Một ngưỡng duy nhất dễ khiến cảnh báo bật/tắt liên tục khi giá trị dao động
 * quanh ngưỡng. Bài 3 định nghĩa hai ngưỡng khác nhau: high để vào cảnh báo,
 * low để thoát. low phải nhỏ hơn high. Khoảng giữa giữ trạng thái hiện tại.
 * Đây là hysteresis theo giá trị, khác chờ đủ số ms như debounce Day 14.
 * Bài này còn yêu cầu K mẫu liên tiếp đủ điều kiện trước mỗi lần đổi trạng thái.
 * K đếm số lần cập nhật, không phải thời gian. Với cửa sổ trượt, các mean
 * liên tiếp dùng nhiều mẫu chung nhau; K lần vượt ngưỡng không có nghĩa
 * bạn có K bằng chứng nhiễu độc lập.
 *
 * Ví dụ low=40, high=60, K=2, ban đầu chưa cảnh báo:
 *   Giá trị:  60, 59, 60, 61, 55, 40, 41, 40, 39
 *   Sự kiện: NONE,NONE,NONE, ON,NONE,NONE,NONE,NONE,OFF
 * Sự kiện ON/OFF xuất hiện một lần khi đổi trạng thái; active là trạng thái
 * kéo dài. Trong dải giữa, cảnh báo không tự trở về false.
 *
 * 8. PHÂN KHỐI DỮ LIỆU KHÔNG ĐƯỢC THAY ĐỔI KẾT QUẢ THUẬT TOÁN
 * Cùng một chuỗi mẫu, xử lý một khối hay chia nhiều khối phải tạo cùng dãy
 * mean và cùng chuyển trạng thái cảnh báo, nếu giữ nguyên đối tượng giữa
 * các khối. Ranh giới nhận UART/DMA không phải ranh giới của cửa sổ lọc.
 * Bài 4 dùng thống kê mẫu thô, bộ lọc và bộ cảnh báo. Không reset khi bắt đầu
 * mỗi khối. Đây là bước chuẩn bị cho tiền xử lý dữ liệu đầu vào TinyML;
 * bản thân bộ lọc và logic ngưỡng này chưa phải mô hình AI được huấn luyện.
 *
 * TỰ NGHIÊN CỨU TRƯỚC KHI NỘP
 * - Tính giới hạn tổng và peak_to_peak; giải thích lựa chọn kiểu số.
 * - Vẽ hai cửa sổ liên tiếp và bảo vệ thiết kế O(1) của bạn.
 * - So sánh xung đơn với bước nhảy; trường hợp nào lọc làm mất sự kiện cần biết?
 * - Tự tạo một chuỗi khiến thay đổi N làm thay đổi lúc cảnh báo bật.
 * - Chứng minh bằng test rằng chia khối không làm thay đổi các sự kiện.
 * Các câu này là phần giải thích cần nộp, không chỉ chạy PASS là xong.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define MA_MAX_SAMPLES 32U
#define ALARM_MAX_CONFIRM 8U

typedef struct {
    int32_t sum;
    int16_t minimum;
    int16_t maximum;
    int16_t mean;
    uint16_t peak_to_peak;
} WindowStats;

typedef struct {
    /* TODO 2S: tự khai báo trạng thái cần thiết; xóa placeholder khi làm. */
    uint8_t window_size;
    int16_t samples[MA_MAX_SAMPLES];
    uint8_t count;
    uint8_t next;  
    int32_t sum;  
} MovingAverage;

typedef struct {
    bool accepted;
    bool ready;
    int16_t mean;
} MAResult;

typedef enum { ALARM_NONE = 0, ALARM_ENTERED, ALARM_LEFT } AlarmEvent;

typedef struct {
    int16_t low;
    int16_t high;
    uint8_t confirm;
    uint8_t streak;
    bool active;
} Alarm;

typedef struct {
    MovingAverage filter;
    Alarm alarm;
} SensorMonitor;

typedef struct {
    bool valid;
    WindowStats raw;
    uint8_t outputs;
    int16_t last_mean;
    bool alarm_active;
    uint8_t entered;
    uint8_t left;
} MonitorReport;

/* BÀI 1 - THỐNG KÊ MỘT CỬA SỔ MẪU. O(count), không sort/malloc.
 * count hợp lệ 1..32; mean chia nguyên về phía 0; peak_to_peak=max-min.
 * Thành công: điền đủ WindowStats, trả true; không sửa samples.
 * NULL hoặc count sai: false, không thay đổi out nếu out khác NULL.
 * Caller cấp đủ bộ nhớ; samples và out không chồng lấn.
 */
bool window_stats(const int16_t *samples, uint8_t count, WindowStats *out)
{
    /* TODO 1 */
    if( samples == NULL || count < 1 || count > 32 || out == NULL   ) return false;
    int16_t max = samples[0];
    int16_t min = samples[0];
    int32_t sum = samples[0];
    for (int i = 1 ; i < count; i++){
        if( max < samples[i]){
            max = samples[i];
        }
        if (min  > samples[i]){
            min = samples[i];
        }
        sum += samples[i];
    }
    out->maximum = max;
    out->minimum = min;
    out->sum = sum;
    out->mean = sum/count;
    out->peak_to_peak = max - min;
    return true;
}

/* BÀI 2A - KHỞI TẠO / CẤU HÌNH LẠI BỘ LỌC.
 * size 1..32: khởi tạo trạng thái rỗng, không giữ mẫu từ cấu hình cũ; true.
 * filter=NULL hoặc size sai: false, không thay đổi đối tượng.
 * Lần khởi tạo đầu không được giả định các trường cũ đã có giá trị hợp lệ.
 */
bool ma_init(MovingAverage *filter, uint8_t size)
{
    /* TODO 2A */
    if( filter == NULL || size < 1 || size > 32 ) return false;
    filter->window_size = size;
    filter->count = 0;
    filter->next = 0;
    filter->sum = 0;
    return true;
}

/* BÀI 2B - NHẬN MỘT MẪU, TÍNH TRUNG BÌNH TRƯỢT O(1).
 * Caller đã ma_init thành công; trường hợp lỗi cần xử lý ở đây là NULL.
 * NULL: {false,false,0}. Hợp lệ: accepted=true, lưu mẫu mới, bỏ mẫu quá cũ.
 * mean dùng tất cả mẫu thực đang giữ, tối đa size mẫu; chia về phía 0.
 * ready=true khi đã có đủ size mẫu; tiếp tục true cho các lần sau.
 * Không quét/sao dịch toàn cửa sổ mỗi lần nhận. Không gọi window_stats ở đây.
 * Không malloc, không dùng trạng thái global/static. Tự thiết kế MovingAverage.
 */
MAResult ma_push(MovingAverage *filter, int16_t sample)
{
    /* TODO 2B */
    if( filter == NULL ) return (MAResult){false,false,0};
    if (filter->count < filter->window_size) {
        
        filter->count++;
    } else {
        
        filter->sum -= filter->samples[filter->next];
    }
    filter->samples[filter->next] = sample;
    filter->sum += sample;
    filter->next++;

    if (filter->next == filter->window_size) {
        filter->next = 0U;
    }

    MAResult result;
    result.accepted = true;
    result.ready = (filter->count == filter->window_size);
    result.mean = (int16_t)(
        filter->sum / (int32_t)filter->count
    );
    return result;
}

/* BÀI 3A - KHỞI TẠO CẢNH BÁO.
 * Hợp lệ khi low<high, confirm trong 1..8, alarm khác NULL.
 * Hợp lệ: lưu cấu hình, active=false, streak=0, trả true.
 * Không hợp lệ: false, không thay đổi alarm.
 */
bool alarm_init(Alarm *alarm, int16_t low, int16_t high, uint8_t confirm)
{
    /* TODO 3A */
    if( alarm == NULL || low > high || confirm < 1 || confirm > 8 || low == high ) return false;
    alarm->high = high;
    alarm->low = low;
    alarm->active =false;
    alarm->streak = 0;
    alarm->confirm = confirm;
    return true;
}

/* BÀI 3B - HYSTERESIS VÀ XÁC NHẬN LIÊN TIẾP. O(1).
 * Alarm đã được init thành công; NULL -> ALARM_NONE.
 * Đang tắt: đủ confirm mẫu liên tiếp >=high -> bật, trả ENTERED một lần.
 * Đang bật: đủ confirm mẫu liên tiếp <=low -> tắt, trả LEFT một lần.
 * Mẫu không đủ điều kiện của trạng thái hiện tại làm streak về 0.
 * Mỗi lần chuyển trạng thái cũng đặt streak=0. Còn lại trả NONE.
 * Không sửa low/high/confirm. Giá trị bằng ngưỡng vẫn được tính.
 */
AlarmEvent alarm_update(Alarm *alarm, int16_t value)
{
    /* TODO 3B */
    if( alarm == NULL ) return ALARM_NONE;
    if( alarm->active == false ){
        if( value >= alarm->high ){
            alarm->streak ++;
            if( alarm->streak == alarm->confirm){
            alarm->active = true;
            alarm->streak = 0;
            return ALARM_ENTERED;
        } 
        }else {
            alarm->streak = 0;
        } 
    } else {
        if( value <= alarm->low ){
            alarm->streak++;
            if( alarm->streak == alarm->confirm){
            alarm->active = false;
            alarm->streak = 0;
            return ALARM_LEFT;
            }
        } else{
            alarm->streak = 0;
        }
    }
    return ALARM_NONE;
}

/* BÀI 4 - XỬ LÝ MỘT KHỐI CẢM BIẾN, GIỮ TRẠNG THÁI QUA CÁC KHỐI.
 * Monitor đã init thành công cả filter và alarm. count 1..32.
 * NULL monitor/samples hoặc count sai: trả report tất cả 0/false;
 * không thay đổi monitor. samples đủ dài và không chồng lấn monitor.
 * Hợp lệ: valid=true; raw là thống kê cả khối đầu vào bằng bài 1.
 * Nhận mọi mẫu theo thứ tự bằng bài 2; chỉ mean có ready=true mới đưa vào bài 3.
 * outputs đếm các mean đủ cửa sổ trong KHỐI NÀY. last_mean là mean cuối
 * đủ cửa sổ, hoặc 0 nếu outputs=0. entered/left đếm sự kiện trong khối.
 * alarm_active là trạng thái cuối. Không reset đối tượng giữa các khối.
 * Không sửa samples. O(count). Không printf/delay/malloc trong các hàm bài tập.
 */
MonitorReport monitor_process(SensorMonitor *monitor, const int16_t *samples, uint8_t count)
{
    /* TODO 4 */
    if( monitor == NULL || samples == NULL || count < 1 || count > 32 ) return (MonitorReport){false,false,0};
    MonitorReport result = { 0};
    bool valid = window_stats(samples,count,&result.raw);
    if (!valid) {
        return result;
    }

    result.valid = true;
     for (uint8_t i = 0U; i < count; i++) {
    MAResult x =  ma_push(&monitor->filter,samples[i]);
    if( x.ready == true ){
        result.outputs++; 
        AlarmEvent y = alarm_update(&monitor->alarm, x.mean);
        result.last_mean = x.mean;
        if( y == ALARM_ENTERED){
            result.entered ++;
        } else if ( y == ALARM_LEFT){
            result.left++;
        }
    }
}
    result.alarm_active = monitor->alarm.active;
    return result;
    
}

/* ==================== KIỂM TRA - KHÔNG PHẢI LỜI GIẢI ====================
 * Chỉ in tình huống lỗi đầu tiên của mỗi bài. Line là dòng kiểm tra,
 * không mặc nhiên là vị trí sai trong lời giải. Tự thêm test nếu cần.
 */
#define CHECK(label, condition) do { \
    if (!(condition)) { \
        printf("  Check failed: %s (line %d)\n", label, __LINE__); \
        return false; \
    } \
} while (0)

static bool test_stats(void)
{
    const int16_t a[] = {-5, -2, 0, 4};
    WindowStats s = {0};
    CHECK("mixed signed samples", window_stats(a, 4U, &s) && s.sum == -3 &&
        s.minimum == -5 && s.maximum == 4 && s.mean == 0 && s.peak_to_peak == 9U);
    const int16_t extremes[] = {INT16_MIN, INT16_MAX};
    CHECK("full int16 range", window_stats(extremes, 2U, &s) &&
        s.sum == -1 && s.mean == 0 && s.peak_to_peak == 65535U);
    const int16_t negative[] = {-3, -2};
    CHECK("negative division", window_stats(negative, 2U, &s) && s.mean == -2);
    CHECK("invalid inputs preserve result", !window_stats(NULL, 2U, &s) &&
        !window_stats(a, 0U, &s) && !window_stats(a, 33U, &s) &&
        !window_stats(a, 4U, NULL) && s.sum == -5 && s.mean == -2 &&
        s.minimum == -3 && s.maximum == -2 && s.peak_to_peak == 1U);
    int16_t many[32];
    for (size_t i = 0U; i < 32U; ++i) many[i] = INT16_MIN;
    CHECK("sum width", window_stats(many, 32U, &s) && s.sum == -1048576 && s.mean == INT16_MIN);
    return true;
}

static bool test_ma(void)
{
    MovingAverage f, other;
    CHECK("init size 4", ma_init(&f, 4U));
    const int16_t input[] = {10, 20, 30, 40, 100};
    const int16_t expected[] = {10, 15, 20, 25, 47};
    for (size_t i = 0U; i < 5U; ++i) {
        MAResult r = ma_push(&f, input[i]);
        CHECK("warm-up and rolling mean", r.accepted && r.mean == expected[i] && r.ready == (i >= 3U));
    }
    CHECK("invalid init", !ma_init(NULL, 4U) && !ma_init(&f, 0U) && !ma_init(&f, 33U));
    MAResult r = ma_push(&f, -10);
    CHECK("invalid init preserved old stream", r.accepted && r.ready && r.mean == 40);
    CHECK("second independent instance", ma_init(&other, 1U));
    r = ma_push(&other, -7);
    CHECK("window of one", r.accepted && r.ready && r.mean == -7);
    r = ma_push(&f, 0);
    CHECK("instances do not share state", r.accepted && r.ready && r.mean == 32);
    CHECK("reinit", ma_init(&f, 7U));
    int16_t reference[7] = {0};
    for (uint32_t i = 0U; i < 200U; ++i) {
        int16_t sample = (int16_t)((int32_t)((i * 97U) % 2001U) - 1000);
        reference[i % 7U] = sample;
        uint32_t used = i < 7U ? i + 1U : 7U;
        int32_t sum = 0;
        for (uint32_t j = 0U; j < used; ++j) sum += reference[j];
        r = ma_push(&f, sample);
        CHECK("many wraps against independent reference", r.accepted &&
            r.ready == (used == 7U) && r.mean == sum / (int32_t)used);
    }
    CHECK("maximum size init", ma_init(&f, 32U));
    for (unsigned int i = 0U; i < 32U; ++i) {
        r = ma_push(&f, INT16_MIN);
        CHECK("large negative accumulator", r.accepted && r.mean == INT16_MIN && r.ready == (i == 31U));
    }
    r = ma_push(NULL, 9);
    CHECK("NULL push", !r.accepted && !r.ready && r.mean == 0);
    return true;
}

static bool test_alarm(void)
{
    Alarm a = {0};
    CHECK("alarm init", alarm_init(&a, 40, 60, 2U) && a.low == 40 &&
        a.high == 60 && a.confirm == 2U && a.streak == 0U && !a.active);
    const int16_t values[] = {60,59,60,61,55,40,41,40,39};
    const AlarmEvent events[] = {ALARM_NONE,ALARM_NONE,ALARM_NONE,ALARM_ENTERED,
        ALARM_NONE,ALARM_NONE,ALARM_NONE,ALARM_NONE,ALARM_LEFT};
    for (size_t i = 0U; i < 9U; ++i) {
        AlarmEvent event = alarm_update(&a, values[i]);
        CHECK("hysteresis and consecutive confirmation", event == events[i] &&
            a.active == (i >= 3U && i < 8U));
    }
    CHECK("invalid init preserves configuration", !alarm_init(&a, 60, 40, 2U) &&
        !alarm_init(&a, 40, 60, 0U) && !alarm_init(&a, 40, 60, 9U) &&
        a.low == 40 && a.high == 60 && a.confirm == 2U && !a.active && a.streak == 0U);
    CHECK("single confirmation", alarm_init(&a, -10, 10, 1U) &&
        alarm_update(&a, 10) == ALARM_ENTERED && alarm_update(&a, 0) == ALARM_NONE && a.active &&
        alarm_update(&a, -10) == ALARM_LEFT && !a.active);
    CHECK("NULL alarm", !alarm_init(NULL, 0, 1, 1U) && alarm_update(NULL, 1) == ALARM_NONE);
    return true;
}

static bool report_empty(MonitorReport r)
{
    return !r.valid && r.raw.sum == 0 && r.raw.minimum == 0 && r.raw.maximum == 0 &&
        r.raw.mean == 0 && r.raw.peak_to_peak == 0U && r.outputs == 0U &&
        r.last_mean == 0 && !r.alarm_active && r.entered == 0U && r.left == 0U;
}

static bool test_monitor(void)
{
    SensorMonitor m, whole;
    CHECK("monitor component init", ma_init(&m.filter, 3U) && alarm_init(&m.alarm, 4, 8, 2U));
    const int16_t first[] = {0,0};
    MonitorReport r = monitor_process(&m, first, 2U);
    CHECK("warm-up does not feed alarm", r.valid && r.outputs == 0U &&
        r.last_mean == 0 && !r.alarm_active && r.entered == 0U && r.left == 0U);
    CHECK("invalid block result", report_empty(monitor_process(&m, NULL, 2U)) &&
        report_empty(monitor_process(&m, first, 0U)) &&
        report_empty(monitor_process(&m, first, 33U)) &&
        report_empty(monitor_process(NULL, first, 2U)));
    const int16_t rise[] = {0,12,12,12};
    r = monitor_process(&m, rise, 4U);
    CHECK("window preserved across blocks and invalid calls", r.valid && r.outputs == 4U &&
        r.last_mean == 12 && r.alarm_active && r.entered == 1U && r.left == 0U &&
        r.raw.sum == 36 && r.raw.minimum == 0 && r.raw.maximum == 12 &&
        r.raw.mean == 9 && r.raw.peak_to_peak == 12U);
    const int16_t fall[] = {0,0,0,0};
    r = monitor_process(&m, fall, 4U);
    CHECK("leave alarm on filtered samples", r.valid && r.outputs == 4U &&
        r.last_mean == 0 && !r.alarm_active && r.entered == 0U && r.left == 1U);
    const int16_t all[] = {0,0,0,12,12,12,0,0,0,0};
    CHECK("whole stream init", ma_init(&whole.filter, 3U) && alarm_init(&whole.alarm, 4, 8, 2U));
    r = monitor_process(&whole, all, 10U);
    CHECK("partition invariant", r.valid && r.outputs == 8U && r.last_mean == 0 &&
        !r.alarm_active && r.entered == 1U && r.left == 1U && r.raw.sum == 36);
    return true;
}

#undef CHECK

static unsigned int show(const char *name, bool ok)
{
    printf("%s: [%s]\n", name, ok ? "PASS" : "FAIL");
    return ok ? 1U : 0U;
}

int main(void)
{
    unsigned int passed = 0U;
    puts("DAY 15 - 4 EXERCISES");
    passed += show("1 - Window statistics", test_stats());
    passed += show("2 - Moving average", test_ma());
    passed += show("3 - Hysteresis", test_alarm());
    passed += show("4 - Sensor monitor", test_monitor());
    printf("Total: %u/4 PASS\n", passed);
    return passed == 4U ? 0 : 1;
}
