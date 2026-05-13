# car.c - Detaylı Kod Açıklaması

## İçindekiler
1. [Genel Bakış](#genel-bakış)
2. [Global Değişkenler](#global-değişkenler)
3. [Başlatma ve Konfigürasyon](#başlatma-ve-konfigürasyon)
4. [Fizik Sistemi](#fizik-sistemi)
5. [Kontrol Sistemi](#kontrol-sistemi)
6. [Çarpışma Yönetimi](#çarpışma-yönetimi)
7. [Grafik Çizimi](#grafik-çizimi)
8. [Yardımcı Fonksiyonlar](#yardımcı-fonksiyonlar)
9. [Özet](#özet)

---

## Genel Bakış

**car.c** arabanın fiziksel davranışlarını, kontrollerini ve görselini yönetir. Burada:
- 2 tekerlekten oluşan araç fizigi simülasyonu
- Yerçekimi ve terazoıta tepki
- Oyuncu kontrolleri (gaz, yön, turbo)
- Zemin çarpışması ve grounding
- Parçacık animasyonları (tekerlek dönüşü)
- Arabanın çizimi (sprite + tekerlek)

---

## Global Değişkenler

```c
static float visualWheelAngle = 0.0f;  // Tekerlek animasyonu (dereceler)
static float startingFuel = 100.0f;    // Oyunun başında araban kaç yakıtla başlayacak
static float turboCharge = 1.0f;       // Turbo enerjisi (0.0 - 1.0)
```

### Car Yapısı (car.h'den)
```c
typedef struct {
    Vector2 pos;           // Arabanın merkezinin konumu
    Vector2 startpos;      // Başlangıç konumu (reset için)
    Vector2 vel;           // Arabanın hızı vektörü
    float width, height;   // Araba boyutları (sprite)
    float angle;           // Dönme açısı (derece)
    float angularVel;      // Dönme hızı (derece/saniye)
    float speed;           // Gaz kuvveti
    float fuel;            // Yakıt miktarı (0-100+)
    Wheel bckw, frntw;     // Arka ve ön tekerlekler
} Car;
```

### Wheel Yapısı
```c
typedef struct {
    Vector2 pos;           // Tekerleğin konumu
    Vector2 vel;           // Tekerleğin hızı
    float radius;          // Tekerleğin yarıçapı (~28 pixel)
    bool grounded;         // Zemin üzerinde mi?
} Wheel;
```

---

## Başlatma ve Konfigürasyon

### 1. SetCarStartingFuel()
```c
void SetCarStartingFuel(float fuel) {
    startingFuel = fuel;
}
```
- **Amacı**: Yeni oyun başlamadan önce yakıt miktarını ayarlamak
- **Kullanım**: Yakıt geliştirmesi uygulandığında
- **Örnek**: `SetCarStartingFuel(130.0f)` → Oyun 130 yakıtla başlar

### 2. Init()
```c
void Init(Car* car)
```

**Arabanın Başlatılması:**
```c
car->startpos = (Vector2){200, 200};
car->pos = car->startpos;
car->width = 240;     // Sprite genişliği
car->height = 120;    // Sprite yüksekliği
car->fuel = startingFuel;
car->speed = 60.0f;   // Gaz gücü sabiti
car->vel = Vector2Zero();
car->angle = 0.0f;    // Yatay başlat
car->angularVel = 0.0f;
```

**Tekerleklerin Başlatılması:**
```c
float spread = car->width / 2.3f;  // Tekerlekler arası mesafe (~104)

// Arka tekerlek
car->bckw.pos = (Vector2){car->pos.x - spread, car->pos.y + 30};
car->bckw.radius = 28.0f;
car->bckw.grounded = false;
car->bckw.vel = Vector2Zero();

// Ön tekerlek
car->frntw.pos = (Vector2){car->pos.x + spread, car->pos.y + 30};
car->frntw.radius = 28.0f;
car->frntw.grounded = false;
car->frntw.vel = Vector2Zero();

turboCharge = 1.0f;  // Turbo hazır
```

---

## Fizik Sistemi

### 1. ApplyGravity()
```c
void ApplyGravity(Car* car)
```

**Yerçekimi Uygulama:**
```c
float dt = GetFrameTime();  // Bu frame'in zamanı (~0.016 sn @ 60 FPS)

car->bckw.vel.y += GRAVITY * dt;     // GRAVITY = 500 units/s²
car->frntw.vel.y += GRAVITY * dt;    // Her tekerlek aşağıya çekilir

car->bckw.vel = Vector2Scale(car->bckw.vel, 0.992f);   // 0.8% hava direnci
car->frntw.vel = Vector2Scale(car->frntw.vel, 0.992f);
```

- **GRAVITY = 500**: Hızlı ama kontrol edilebilir çekim
- **0.992f**: Hava direnci (daha gerçekçi hareket)
- **Etkiniz**: Tekerlekler sürekli aşağı çekilir

### 2. Gas() - Gaz Verme
```c
void Gas(Car* car, int speed, bool turbo)
```

**Turbo Sistemi:**
```c
float turboMultiplier = turbo ? 1.95f : 1.0f;    // Turbo 1.95x güç
float turboDrain = turbo ? 0.55f * dt : 0.0f;   // Turbo 0.55 unit/s yok ediyor

if (turbo && turboCharge <= 0.0f) {
    turbo = false;  // Turbo tükendi
}

if (turbo) {
    turboCharge -= turboDrain;  // Turbo enerjisini tükle
} else {
    turboCharge += 0.25f * dt;  // Yavaş yavaş doltur (0.25 unit/s)
}
```

**Gaz Kuvveti Hesaplama:**
```c
float power = car->speed * 2.75f * turboMultiplier * dt * speed;
//            |         |      |                    |   |
//            |         |      |                    |   └─ İleri (+1) veya Geri (-1)
//            |         |      |                    └───── Zaman
//            |         |      └──────────────────────── Turbo çarpanı
//            |         └────────────────────────────── Kuvvet sabiti (2.75)
//            └──────────────────────────────────────── Araba hızı (60)
```

**Tekerleklere Kuvvet Uygula:**
```c
if (car->bckw.grounded && car->bckw.vel.x < 420) {
    car->bckw.vel.x += power;      // Arka tekerleğe güç ver
    car->frntw.vel.y -= power * 0.3f;  // Ön tekerleği havaya kaldır
}
if (car->frntw.grounded && car->bckw.vel.x < 420) {
    car->frntw.vel.x += car->speed * FRICTION * 1.75f * dt * speed;
}
```

**Turbo Spin:**
```c
if (turbo) {
    car->angularVel += speed * 3.0f * dt;  // Turbo sırasında dönüş artır
}
```

**Yakıt Tüketimi:**
```c
car->fuel -= 0.10f;  // Her frame 0.10 yakıt tüket
```

### 3. Rotate() - Arabanın Dönüşü
```c
void Rotate(Car* car)
```

**Hız Bonusu:**
```c
float speedBonus = Vector2Length((Vector2){ car->bckw.vel.x, car->bckw.vel.y }) / 120.0f;
if (speedBonus > 1.0f) speedBonus = 1.0f;
```
- Tekerleklerin toplamı hızlı ise daha hızlı döner (akrobasi çeviri)

**Dönme Kuralları:**
```c
if (car->bckw.grounded && car->frntw.grounded) {
    // Her iki tekerlek zeminde → normal dönüş
    car->angle += ROTATIONSPEED * (0.4f + speedBonus) * dt;
    // ROTATIONSPEED = 150 derece/saniye
}
else if (car->bckw.grounded && !car->frntw.grounded) {
    // Sadece arka tekerlek → yavaş dönüş (ön kaldırma)
    car->angle += (ROTATIONSPEED/5) * dt;
}
else if (!car->bckw.grounded && car->frntw.grounded) {
    // Sadece ön tekerlek → yavaş dönüş (arka kaldırma)
    car->angle += (ROTATIONSPEED/5) * dt;
}
```

### 4. FixAxle() - Tekerlekleri Bağla
```c
void FixAxle(Car* car)
```

**Sorun**: Tekerlekler bağımsızca hareket ediyor, araba uzanabilir.

**Çözüm**: Tekerlekler arasındaki mesafeyi sabit tut
```c
float distance = Vector2Distance(car->frntw.pos, car->bckw.pos);
float targetDist = 190.0f;  // Hedef tekerlek arası mesafe
if (distance < 0.001f) return;  // Sıfır mesafe kontrolü

float error = (targetDist - distance) / distance;  // Hata oranı
Vector2 correction = Vector2Scale(
    Vector2Subtract(car->frntw.pos, car->bckw.pos), 
    error * 0.5f
);

car->bckw.pos = Vector2Subtract(car->bckw.pos, correction);  // Arka geriye
car->frntw.pos = Vector2Add(car->frntw.pos, correction);     // Ön ileri
```

**Araba Pozisyonunu Güncelle:**
```c
car->pos = Vector2Lerp(car->bckw.pos, car->frntw.pos, 0.5f);
car->pos.y -= 25;  // Merkezi biraz yukarı çek

car->angle = atan2f(
    car->frntw.pos.y - car->bckw.pos.y, 
    car->frntw.pos.x - car->bckw.pos.x
) * RAD2DEG;  // Tekerlekler arasındaki çizginin açısı
```

---

## Kontrol Sistemi

### 1. Control()
```c
void Control(Car* car)
```

**Turbo Kontrolü:**
```c
bool turbo = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
bool throttleHeld = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_LEFT);
float dt = GetFrameTime();

if (!throttleHeld || !turbo) {
    turboCharge += 0.30f * dt;  // Gaz bırakılırsa turbo dolarır
    if (turboCharge > 1.0f) turboCharge = 1.0f;
}
```

**Gaz Kontrolleri:**
```c
if (car->fuel > 0) {
    if (IsKeyDown(KEY_RIGHT)) {
        Gas(car, 1, turbo);   // İleri
        Rotate(car);
    }
    else if (IsKeyDown(KEY_LEFT)) {
        Gas(car, -1, turbo);  // Geri
        Rotate(car);
    }
}
```

**Havada Akrobasi:**
```c
if (!car->bckw.grounded && !car->frntw.grounded) {
    if (IsKeyDown(KEY_RIGHT)) {
        car->frntw.vel.y += 50.0f * dt;  // Ön yukarı
        car->bckw.vel.y -= 50.0f * dt;   // Arka aşağı
    }
    if (IsKeyDown(KEY_LEFT)) {
        car->frntw.vel.y -= 50.0f * dt;  // Ön aşağı
        car->bckw.vel.y += 50.0f * dt;   // Arka yukarı
    }
}
```

---

## Çarpışma Yönetimi

### 1. CheckCollision() - Zemin Çarpışması
```c
void CheckCollision(Car* car, Wheel* wheel)
```

**Zemin Yüksekliğini Kontrol Et:**
```c
float groundY = GetTerrainY(wheel->pos.x);  // X konumundaki zemin
float rawSlope = GetTerrainSlopeAngle(wheel->pos.x);  // Zemin eğimi
float slopeAngle = fabsf(rawSlope);
float surfaceY = groundY - wheel->radius;  // Tekerleğin yüzey konumu
```

**Çarpışma Tespiti:**
```c
if (wheel->pos.y + wheel->radius > groundY) {
    // Tekerlek zemine batsı → çarpışma!
    float impactSpeed = fabsf(wheel->vel.y);  // Çarpışma hızı
    wheel->pos.y = surfaceY;  // Tekerleği yüzeyde konumlandır
```

**Sıçrama Fiziği:**
```c
if (impactSpeed > 20.0f) {
    wheel->vel.y = -impactSpeed * 0.65f;  // Çarpışma hızının %65'i geri
    
    if (impactSpeed > 40.0f) {
        // Sert çarpışma → araba dönüş ekle
        if (wheel == &car->bckw) {
            car->angularVel += 1.0f * impactSpeed * 0.8f;  // Arka tekerlek
        } else {
            car->angularVel -= 1.0f * impactSpeed * 0.8f;  // Ön tekerlek
        }
    }
} else {
    wheel->vel.y = 0.0f;  // Zayıf çarpışma → sadece dur
}

wheel->vel.x *= 0.92f;  // Hızda %8 kayıp (tüm çarpışmalarda)
```

**Grounding Kuralı:**
```c
if (rawSlope < 0.0f && slopeAngle > 45.0f) {
    wheel->grounded = false;  // 45°'den dik iniş → düş
} else {
    wheel->grounded = true;   // Çıkış veya hafif eğim → zeminli
}
```

---

## Grafik Çizimi

### 1. DrawCarTexture()
```c
void DrawCarTexture(Car* car, Texture2D bodyTex, Texture2D wheelTex)
```

**Araba Gövdesini Çiz:**
```c
Rectangle source = { 0, 0, (float)bodyTex.width, (float)bodyTex.height };
Rectangle dest = { car->pos.x, car->pos.y, car->width, car->height };
Vector2 origin = { car->width / 2.0f, car->height * 0.95f };
DrawTexturePro(bodyTex, source, dest, origin, car->angle, WHITE);
```
- **origin**: Dönme merkezini arabanın altına (tekerlekler) yerleştir
- **car->angle**: Dönme açısı uygulan

**Tekerlekleri Çiz:**
```c
float vSize = 90.0f;  // Tekerlek sprite boyutu
Vector2 vOrigin = { vSize / 2.0f, vSize / 2.0f };  // Ortadan dön

// Arka tekerlek
DrawTexturePro(wheelTex, 
    (Rectangle){0, 0, (float)wheelTex.width, (float)wheelTex.height},
    (Rectangle){car->bckw.pos.x, car->bckw.pos.y, vSize, vSize},
    vOrigin, 
    visualWheelAngle + car->angle,  // Tekerlek + araba açısı
    WHITE
);

// Ön tekerlek (aynı şekilde)
DrawTexturePro(wheelTex,
    ...
    visualWheelAngle + car->angle,
    WHITE
);
```

### 2. Tekerlek Animasyonu
```c
// Update() içinde:
if (car->bckw.grounded || car->frntw.grounded) {
    visualWheelAngle += car->bckw.vel.x * 0.5f;  // Hızla orantılı
} else {
    visualWheelAngle += car->bckw.vel.x * 0.1f;  // Havada daha yavaş
}
```

---

## Yardımcı Fonksiyonlar

### 1. GetCarAverageSpeed()
```c
float GetCarAverageSpeed(const Car* car) {
    return fabsf((car->bckw.vel.x + car->frntw.vel.x) * 0.5f);
}
```
- **Amacı**: İki tekerlekteki ortalama hız
- **Kullanım**: HUD'da hız gösterimi, zoom kontrolü

### 2. CarIsGrounded()
```c
bool CarIsGrounded(const Car* car) {
    return car->bckw.grounded || car->frntw.grounded;
}
```
- **Amacı**: En az bir tekerlek zeminde mi?
- **Kullanım**: İnsan yer kontrolleri, parçacık efektleri

### 3. CarIsFlipped()
```c
bool CarIsFlipped(const Car* car) {
    float angle = fmodf(car->angle, 360.0f);
    if (angle < -180.0f) angle += 360.0f;
    if (angle > 180.0f) angle -= 360.0f;
    
    return CarIsGrounded(car) && fabsf(angle) > 150.0f;
}
```
- **Amacı**: Araba ters mi (döndü mü)?
- **Koşul**: 
  - Açı 150°'den fazla (her yöne) VE
  - En az bir tekerlek zeminde
- **Kullanım**: Oyun bitti koşulu

---

## Update() - Ana Fizik Güncellemesi

```c
void Update(Car* car, Collectible* items, int itemCount)
```

**Kontrol ve Yerçekimi:**
```c
Control(car);          // Oyuncu inputları işle
ApplyGravity(car);     // Tekerlekleri aşağı çek
```

**Eğimli Tepeler Etkisi:**
```c
if (car->bckw.grounded || car->frntw.grounded) {
    float dt = GetFrameTime();
    float avgWheelX = (car->bckw.pos.x + car->frntw.pos.x) * 0.5f;
    float slopeAngleDeg = GetTerrainSlopeAngle(avgWheelX);
    float slopeAngle = slopeAngleDeg * DEG2RAD;
    float slopePull = sinf(slopeAngle) * 92.0f * dt;
    
    // Çıkışta yardım
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_LEFT)) {
        float hillAssist = fabsf(slopeAngleDeg) * 1.15f * dt;
        slopePull += (slopeAngleDeg >= 0.0f ? hillAssist : -hillAssist);
    }
    
    car->bckw.vel.x += slopePull;
    car->frntw.vel.x += slopePull;
}
```
- **Mantık**: Çıkışta oyuncu yardım alır, inişte doğal yer çekimi

**Pozisyonları Güncelle:**
```c
car->bckw.pos = Vector2Add(car->bckw.pos, car->bckw.vel);
car->frntw.pos = Vector2Add(car->frntw.pos, car->frntw.vel);
CheckCollision(car, &car->bckw);
CheckCollision(car, &car->frntw);
FixAxle(car);
```

**Havada Dönüş:**
```c
float dt = GetFrameTime();
if (!car->bckw.grounded && !car->frntw.grounded) {
    car->angle += car->angularVel * dt;
    car->angularVel *= 0.99f;  // Hava direnci
} else {
    car->angularVel *= 0.85f;  // Zeminli ise daha hızlı damp
}
```

---

## Özet: Araç Fiziği Akışı

1. **Control()** → Oyuncu tuşlarını oku
2. **Gas()** → Gaz kuvvetini hesapla ve uygula
3. **Rotate()** → Arabanın açısını güncelle
4. **ApplyGravity()** → Tekerleklere yerçekimi uygula
5. **Update() içinde**:
   - Tekerleklerin konumlarını hız ile güncelle
   - **CheckCollision()** → Zemini kontrol et
   - **FixAxle()** → Tekerlekler arasını düzelt
   - Arabanın başlangıç konumundan mesafesini takip et

---

## Teknik Sabitler

```c
GRAVITY = 500.0f        // Yerçekimi (units/s²)
FRICTION = 0.8f         // Temel hava direnci
ROTATIONSPEED = 150.0f  // Dönme hızı (derece/saniye)
```

### Tekerlek Özellikleri
```c
radius = 28.0f          // Tekerlek boyutu (pixel)
spread = car->width / 2.3f  // Tekerlekler arası mesafe (~104 pixel)
targetDist = 190.0f     // Hedef tekerlek arası mesafe
```

### Gaz Özellikleri
```c
speed = 60.0f           // Gaz kuvveti sabiti
max_speed = 420.0f      // Maximum hız
turbo_multiplier = 1.95 // Turbo gücü
fuel_drain = 0.10       // Frame başı yakıt tüketimi
turbo_drain = 0.55      // Saniye başı turbo tüketimi
turbo_charge_rate = 0.25  // Saniye başı turbo şarj edilmesi
```

