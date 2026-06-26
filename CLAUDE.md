# Ashen Depths — دليل المشروع (CLAUDE.md)

لعبة منصّات 2D بـ **C++17 + Raylib**، أسلوب Hollow Knight / Cuphead، لور "السحر الأسود" (فساد ناتج عن الجشع والمشاعر السلبية). برانش `ashen-depths`، يُرفع على `git@github.com:abdoo343/mygame.git` (SSH).

**بناء/تشغيل:** `make` ثم `./mygame`. تحذيرات InventorySystem (signed/unsigned) قديمة وغير مؤذية.

## 🧭 الحالة الحالية
- مُنجَز (engine): **F1** أساس Raylib → **F1.1** قفز → **F2** ضربة+باري → **F3** خرائط → **F4** ذكاء العدو → **جولة تلميع**.
- مُنجَز (تحويل RPG — **مكتمل Phases 0–6 ✓**): فصل المنطق عن I/O + فكّ تلوّث colors.h · Composition (PlayerEntity يحمل Player*، EnemyEntity يحمل optional<Enemy>) · HP/ضرر/كرت/درع حقيقي · vector أعداء + 10 أنواع · XP عند القتل · شاشة حقيبة (I) · شاشة ترقية (LEVEL_UP) · loot pickups · Quick Wins (Enemy::Update، Mount::rest، InventorySystem، Tilemap SPIKE/DOOR).
- **مراجعة سب-إيجنتس نهائية تمّت** وصُلّحت أخطاؤها (destructor للـ EquipmentSystem، تطبيق بونص الدرع، تحرير pickups عند الإغلاق).
- مُنجَز (Backlog حركة/إحساس + بوس): **Dash** (i-frames، air-dash مرة) · **Wall cling + jump** · **Checkpoints** (respawn يحفظ التقدّم) · **Juice** (screen shake + hit-stop + i-frames بعد الضرب) · **البوس الأول "The First Corruption"** (مرحلتان، هجمات متلغرفة، شريط HP). كل وحدة: سب-إيجنت ينفّذ → أراجع وأصلّح → بناء نظيف → commit.
- مُنجَز (أخطار/أبواب): **أضرار الـ spikes** (ضرر + i-frames + ارتداد لآخر أرض آمنة، والـ dash يعبر) و**الانتقال عبر الـ doors** (وقوف + `↑/W` → المستوى الآخر مع تبديل الثيم). البلاطات صارت حيّة.
- **التوثيق الشامل:** انظر [DOCUMENTATION.md](DOCUMENTATION.md).
- **الـ Backlog المتبقّي:** الصوت + الـ sprites (تحتاج أصول خارجية)، Settings، Save/Load، مناطق/مستويات إضافية (الأبواب حالياً تبدّل بين المستويين)، theme الـ Transition، آلية الشفاء/Focus، أعداء/بوسات إضافية.
- البناء نظيف تماماً (0 تحذيرات). كل فيتشر مرفوع بـ commit منفصل على `ashen-depths`.

---

## 🧠 القرار المعماري الأساسي (الرأي أول)
استخدم **Composition، مو Merge:**
- `*Entity` (PlayerEntity / EnemyEntity) = طبقة الفيزياء + الرسم (raylib).
- الكلاسات القديمة (Player / Enemy) = طبقة الأرقام (HP, ATK, Inventory, XP).
- الـ Entity **يحتوي** على الـ stats object — لا ينسخ الأرقام ولا يكررها.

**التحدّي الأكبر:** الكود القديم يستخدم `cout` / `cin >>` بأماكن كثيرة. الـ `cin` يوقّف الـ real-time loop، فلازم **تفصل المنطق عن الـ I/O** قبل أي ربط. هذا أساس كل الـ phases.

---

## 📋 المهام (Phases)

### Phase 0 — أساس الجسر (Bridge Foundation)
- [ ] ثبّت نمط الـ Composition: كل `PlayerEntity`/`EnemyEntity` يحمل stats object (`Player`/`Enemy`) بدل ما يكرر الـ HP/ATK.
- [ ] **شيل الـ `cout`/`cin` من منطق اللعب الأساسي** في `Character`, `Player`, `Enemy` (مثل `takeDamage`, `heal`, `gainExperience`) — تغيّر state وترجع، والرسم بـ raylib.
- [ ] أضف getters للـ stats (`Player::getCurrentHealth()`, `getMaxHealth()`...) حتى طبقة الـ Entity تقرأ الأرقام بدون ما تلمس الـ internals.
- [ ] علّم كل دالة فيها `cin` blocking (اختيار level-up داخل `gainExperience()`، وفي `GameManager`/`MenuHandler`) للاستبدال بـ Phase 4–5.

### Phase 1 — ربط Player stats بـ PlayerEntity
- [ ] HP masks تشتغل من `Player.currentHealth` بدل `currentMasks/maxMasks` الثابتة.
- [ ] ضرر اللاعب = `attackPower + myGear.getBonusDamage()` بدل `enemy.receiveDamage(1)` الثابت بالـ main.cpp.
- [ ] انقل الـ crit roll من `attackTarget()` القديمة (`10 + getTotalLuck()`) للـ hit resolution الجديد.
- [ ] لما اللاعب ينضرب، مرّر الضرر عبر `Player::takeDamage()` (مع armor/defense) بدل بس إنقاص mask.

### Phase 2 — ربط Enemy stats + أعداء متعددين
- [ ] بدّل `EnemyEntity enemy;` بـ `std::vector<EnemyEntity>` — عدو لكل نقطة بالـ `enemySpawns` (مو بس `[0]`).
- [ ] كل `EnemyEntity` يحمل `Enemy` stats object (HP, ATK, XP reward).
- [ ] انقل الـ hit-resolution على كل الأعداء؛ تعامل مع defeated.
- [ ] اربط الـ 10 أنواع من `createEnemies()` بأعداء raylib قابلين للـ spawn (HP/سرعة/ضرر مختلفة).

### Phase 3 — نقل منطق القتال (Combat Resolution)
- [ ] انقل معادلات crit + parry + damage من `CombatManager`/`attackTarget()` للتصادم الحي بالـ main.cpp.
- [ ] عند موت العدو، نادِ `Player::gainExperience(enemy.getXPReward())`.
- [ ] فعّل الـ loot drop (Phase 6) بدل رسائل الـ `cout`.

### Phase 4 — واجهة الحقيبة والتجهيز (Visual UI)
- [ ] شاشة inventory داخل اللعبة (`GameState::INVENTORY` جديدة) تعرض أغراض `myBag` بصرياً.
- [ ] تجهيز/استخدام الأغراض بالكيبورد أو الماوس (بدل قوائم `cin`).
- [ ] اعرض التجهيز الحالي (`myGear.showEquipment()` → بصرياً على الشاشة).

### Phase 5 — نظام التطوّر المرئي (Visual Leveling)
- [ ] بدّل اختيار `cin >>` بالـ level-up داخل `gainExperience()` بشاشة upgrade (pause + اختيار Vitality/Strength).
- [ ] أضف شريط XP بالـ HUD.

### Phase 6 — الـ Loot والـ Pickups بالعالم
- [ ] اصنع `Pickup` entity (غرض مطروح بالعالم) يظهر عند موت العدو حسب جدول الـ loot القديم.
- [ ] التقاط عند تلامس اللاعب → `myBag.addItem()`.

---

## 🐛 إصلاحات سريعة (بأي وقت — Quick Wins)
- [ ] `Enemy::Update()` — الشرط معكوس: `if (!isAlive)` لازم يصير `if (isAlive)`.
- [ ] `Mount::rest()` — رسالة النجاح جوّا الـ clamp `if`، ما تطبع بالـ rest العادي.
- [ ] `InventorySystem::addItem()` — `items.size() < capacity` مقارنة signed/unsigned؛ cast لـ `size_t`.
- [ ] `Tilemap` — `TileType` بس `EMPTY/SOLID`؛ وسّعها بـ `SPIKE/DOOR` للأخطار/الانتقالات.

---

## 🎯 Backlog — فيتشرز منصّات جديدة (بعد ما يخلص التحويل)
- [ ] **الصوت** (SFX + موسيقى) — أكبر قفزة بإحساس اللعبة
- [ ] **Sprites + Animation** — بدل المربعات والدوائر
- [ ] **i-frames + Knockback** بعد ما تنضرب
- [ ] **Checkpoints + نقاط إحياء**
- [x] **أخطار البيئة** (spikes ✓ ضرر+ارتداد؛ حفر تقتل لاحقاً)
- [ ] **قدرات حركة** (Dash، Double Jump، Wall Jump)
- [ ] **mechanic الشفاء / Focus**
- [ ] **Screen Shake + Hit-stop**
- [ ] **نظام Save/Load**
- [ ] **Settings menu** (صوت، fullscreen، تغيير أزرار)
- [ ] استخدام theme الـ **TRANSITION** المعطّل
- [x] **انتقال بين levels** عبر doors (يبدّل بين المستويين حالياً)

---

## 🛠️ طريقة العمل
- لغة الرد: **عربي عراقي**. فيتشر واحد لكل إشارة "go" (yes/يلة/كمل).
- بعد كل فيتشر: اشرح باختصار، حدّث `CHANGELOG.md` (الأحدث فوق)، ثم `commit` + `push` على `ashen-depths`.
- ابدأ بـ **Phase 0** قبل أي شي — بدونه باقي الـ phases تتعقّد.
- لما نخلص مهمة، علّم الـ checkbox `[x]` وحدّث سطر "الـ Phase الحالي" فوق.
