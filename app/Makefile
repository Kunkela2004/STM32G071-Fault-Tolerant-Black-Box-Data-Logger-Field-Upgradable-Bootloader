# Một số định nghĩa: 
# GCC (GNU Compiler Collection)
# Linker (GNU ld)
# GCC Compiler: biên dịch file .c -> .0
# GCC Deiver: Điều phối quá trình build, gọi compiler và linker khi cần
#### Lưu ý: GCC đang gọi trên command line thực chất còn đóng vai trò GCC Driver

# Cụ thể: 
# - GCC Driver gọi GNU Linker.
# - GNU Linker mới là chương trình trực tiếp thực hiện công việc linking.


CC = arm-none-eabi-gcc
MCU = -mcpu=cortex-m0plus -mthumb

# makefile tự tìm trong thư mục target của openOCD
OCD_TARGET = target/stm32g0x.cfg 


# C:/OpenOCD/share/openocd/scripts/target/stm32g0x.cfg
INCLUDE = -I../third_party/cmsis_core/Include \
		  -I../third_party/cmsis_device_g0/Include \
		  -Iinc

# CFLAGS là các cờ dành cho quá trình compile các file .c thành các file .o
# LDFLASG là các cờ dành cho quá trình linker các file .o thành các file .elf


# -O2: bật tối ưu code
# --ffunction-sections: đưa các hàm ra các section riêng
# --fdata-sections: đưa các biến ra các section riêng
# -std=c99: sử dụng phiên bản C C99
# -Wall -Wextra: bật cảnh báo code đáng ngờ
# -g: ghi vào file.elf bảng nối lệnh máy với dòng code, để debugger dùng
# -MMD: khi biên dịch file.c thành file.o, thì biên dịch thêm 1 file.d (dependency) liệt kê các file.h mà file.c đã include
# -MD: bảo GCC viết thêm 1 dòng target trống cho mỗi file.h, để khi gặp, nó sẽ build lại mà không lấy file.d cũ
CFLAGS = $(MCU) -O2 -ffunction-sections -fdata-sections -std=c99 -Wall -Wextra -g -MMD -MP


# -nostartfiles: không tự động liên kết các file startup mặc định
# --specs=nano.specs: sử dụng cấu hình thư viện Newlib nano (thư viện tối ưu cho lập trình nhúng)
# -T test.ld: sử dụng linkerscript tên là test.ld
# -wl,-Map=test.map: tạo file map có tên là test.map
# -Wl,--gc-sections: loại bỏ các section không cần thiết
# -Wl có nghĩa là GCC hãy chuyển lệnh phía sau cho linker
LDFLAGS = $(MCU) -nostartfiles --specs=nano.specs -T linker/app.ld -Wl,-Map=build/app.map -Wl,--gc-sections 

# OBJS là đại diện cho các file đầu vào của app.elf
OBJS = build/main.o build/startup.o build/clock.o build/systick.o build/led.o build/button.o build/uart.o


# DEPS: cứ thấy kết thúc bằng .o thì thay bằng.d
DEPS = $(OBJS:.o=.d)

# $< đại diện cho file đầu vào 
# $@ đại diện cho file đầu ra
# -p: nếu thư mục này đã tạo rồi thì cứ thế bỏ qu không báo lỗi
build/%.o: src/%.c 
	mkdir -p "build"
	$(CC) -c $(CFLAGS) $(INCLUDE) $< -o $@    

build/app.elf: $(OBJS) linker/app.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@


# PHONY chỉ định rằng, các phần sau đây không phải là 1 file cần tạo, chỉ là tên của 1 hành động
.PHONY: clean flash
clean: 
	rm -rf "build"
flash: build/app.elf
	openocd -f interface/stlink.cfg -c "transport select swd" -f $(OCD_TARGET) -c "program build/app.elf verify reset exit"
-include $(DEPS)