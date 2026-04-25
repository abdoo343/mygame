# اسم اللعبة
TARGET = mygame

# مسار المجلدات
SRC_DIR = src
INC_DIR = include

# جلب ملف الـ main وكل ملفات الـ cpp
SOURCES = main.cpp $(wildcard $(SRC_DIR)/*.cpp) $(wildcard $(SRC_DIR)/*/*.cpp)

# مكتبات الرسوميات الخاصة بـ Raylib لنظام لينكس
LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# امر البناء 
all:
	g++ $(SOURCES) -I$(INC_DIR) -o $(TARGET) $(LIBS)

# امر التشغيل
run: all
	./$(TARGET)