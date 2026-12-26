# HB100 Radar Hız Ölçer (STM32 Nucleo-F072RB)

HB100 Doppler radar sensörü ile hareketli bir cismin hızını ölçüp 16x2 LCD ekranda gösteren proje.
STM32CubeMX ile yapılandırılmış, Keil µVision (MDK-ARM) ile geliştirilmiştir.

## Uygulama videosu

[![Uygulama videosu](docs/demo.gif)](docs/Application.mp4)

Tam videoyu açmak için görsele tıklayın: [Application.mp4](docs/Application.mp4)

## Devre şeması

![Devre şeması](docs/sematik.png)

## Malzemeler

- STM32 Nucleo-F072RB
- HB100 radar sensörü
- MCP6002 I/P op-amp
- QAPASS LCD 1602A (I2C'siz)
- Potansiyometre (LCD kontrast ayarı)
- Direnç, kondansatör, 1N4001 diyot (değerler şemada), breadboard ve jumper kablolar

## Pin bağlantıları

| Nucleo | Görev |
|---|---|
| A0 (PA0) | Yükselteç çıkışı (ADC_IN0) |
| D5 (PB4) | LCD RS |
| D4 (PB5) | LCD E |
| D6 (PB10) | LCD D4 |
| D7 (PA8) | LCD D5 |
| D8 (PA9) | LCD D6 |
| D9 (PC7) | LCD D7 |

## Çalışma prensibi

1. HB100'ün zayıf IF sinyali MCP6002 üzerinde iki katlı olarak yükseltilir (yaklaşık 100 x 22).
2. TIM3 tetiklemesiyle ADC sinyali 10 kHz'de örnekler, veriler DMA ile belleğe aktarılır.
3. Sinyalin orta seviyeden yükselen geçişleri sayılarak Doppler frekansı bulunur.
4. Hız hesaplanır: `v (km/h) = f (Hz) / 19,49`

Uygulama kodu `Core/Src/app.c` dosyasındadır.

## Çalıştırma

1. `MDK-ARM/HB100_RadarProject.uvprojx` dosyasını Keil µVision ile açın.
2. **F7** ile derleyin.
3. Kartı USB ile bağlayıp **F8** ile yükleyin.

## Sınırlamalar

- Yükselteçteki geri besleme kondansatörleri yüksek frekansları zayıflatır, devre düşük hızlar (el hareketi gibi) için uygundur.
- Sensöre doğru veya sensörden uzağa olan hareket ölçülür. Açılı harekette okunan hız gerçek hızdan düşük olur.

## İletişim

- aytacbaran01@hotmail.com
