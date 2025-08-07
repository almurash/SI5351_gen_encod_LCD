#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <si5351mcu.h>
#include <RotaryEncoder.h> // Библиотека для работы с энкодером

// Инициализируем дисплей
LiquidCrystal_I2C lcd(0x27, 16, 2); // Адрес дисплея и размер (16 символов, 2 строки)

// Инициализируем SI5351
Si5351mcu mySi5351; // Новый класс

// Определяем частоты
double clk0_freq_khz = 14074.00; // 14074 кГц // устанавливаем начальную частоту на выходе clk0
double clk1_freq_khz = 8000.00;   // 8000 кГц // устанавливаем частоту на выходе clk1

// Пины для энкодера
const int pinCLK = 2; // Пин энкодера CLK (или S1, или А) подсоединяем в пину D2 Arduino
const int pinDT = 3;  // Пин энкодера DT (или S2, или B) подсоединяем в пину D3 Arduino
const int pinSW = 4;  // Пин кнопки энкодера SW подсоединяем в пину D3 Arduino
// выводы энкодера GND и 5V подсоединяются к одноименным пинам Ардуино

// Инициализируем энкодер
RotaryEncoder encoder(pinCLK, pinDT);
int lastEncoderPos = 0; // Для отслеживания положения энкодера

// Массив для шагов перестройки
const double stepSizes[] = {10.0, 100.0, 1000.0, 10000.0, 100000.0, 1000000.0}; // Шаги в Гц
int currentStepIndex = 0; // Индекс текущего шага

void setup() {
  Wire.begin();                    // Инициализируем I²C
  lcd.init();                      // Инициализируем дисплей
  //lcd.backlight();                 // Включаем подсветку

  // Инициализируем SI5351 с указанием частоты кварца 25 МГц и коррекция
  mySi5351.init(25000000UL); // Явно указываем частоту кварца 25 МГц
  mySi5351.correction(3200); // коэффициент коррекции, подбирается экспериментально

  mySi5351.setPower(0, SIOUT_4mA);// установка выходного тока (мощности) выхода clk0
  mySi5351.setPower(1, SIOUT_2mA);// установка выходного тока (мощности) выхода clk1
  mySi5351.reset();                // перезапуск генератора

  // Устанавливаем частоты
  mySi5351.setFreq(0, clk0_freq_khz * 1000ULL); // Умножаем на 1000, чтобы передать герцы
  mySi5351.setFreq(1, clk1_freq_khz * 1000ULL);

  // Выводим частоты на дисплей
  updateDisplay();
}

void loop() {
  encoder.tick(); // Обновляем состояние энкодера

  int newPos = encoder.getPosition(); // считываем новую позицию энкодера
  if (newPos != lastEncoderPos) {
    long delta = newPos - lastEncoderPos;
    lastEncoderPos = newPos;

    // Изменяем частоту на текущий шаг перестройки
    clk0_freq_khz += delta * (stepSizes[currentStepIndex] / 1000.0); // Преобразуем шаг в кГц
    if (clk0_freq_khz < 0) clk0_freq_khz = 0; // Ограничиваем минимальное значение

    // Устанавливаем новую частоту
    mySi5351.setFreq(0, clk0_freq_khz * 1000ULL); // Умножаем на 1000, чтобы передать герцы

    // Обновляем дисплей
    updateDisplay();
  }

  // Проверяем нажатие кнопки
  if (digitalRead(pinSW) == LOW) {
    delay(100); // задержка для устранения дребезга
    if (digitalRead(pinSW) == LOW) {
      currentStepIndex = (currentStepIndex + 1) % (sizeof(stepSizes) / sizeof(stepSizes[0])); // Переключаем шаг
      updateDisplay(); // Обновляем дисплей для отображения нового шага
    }
  }
}

// Процедура обновления дисплея
void updateDisplay() {
  lcd.clear();                     // Очищаем дисплей
  lcd.setCursor(0, 0);            // Курсор в начало первой строки
  lcd.print("CLK0: ");
  lcd.print(clk0_freq_khz, 2);    // Частоту выводим с точностью до сотых долей кГц
  lcd.print(" kHz");

  lcd.setCursor(0, 1);            // Курсор в начало второй строки
  lcd.print("Step: ");
  
  // Определяем единицы измерения для шагов, чтобы отображались соответственно Гц, кГц, МГц
  if (stepSizes[currentStepIndex] < 1000) {
    lcd.print(stepSizes[currentStepIndex]); // В Гц
    lcd.print(" Hz");
  } else if (stepSizes[currentStepIndex] < 1000000) {
    lcd.print(stepSizes[currentStepIndex] / 1000.0); // В кГц
    lcd.print(" kHz");
  } else {
    lcd.print(stepSizes[currentStepIndex] / 1000000.0); // В МГц
    lcd.print(" MHz");
  }
}
