# Ashen Depths — دليل المشروع (CLAUDE.md)

لعبة منصّات 2D بـ **C++17 + Raylib**، أسلوب Hollow Knight / Cuphead، لور "السحر الأسود" (فساد ناتج عن الجشع والمشاعر السلبية). برانش `ashen-depths`، يُرفع على `git@github.com:abdoo343/mygame.git` (SSH).

**بناء/تشغيل:** `make` ثم `./mygame`. تحذيرات InventorySystem (signed/unsigned) قديمة وغير مؤذية.

## 🧭 الحالة الحالية
- مُنجَز (engine): **F1** أساس Raylib → **F1.1** قفز → **F2** ضربة+باري → **F3** خرائط → **F4** ذكاء العدو → **جولة تلميع**.
- مُنجَز (تحويل RPG — **مكتمل Phases 0–6 ✓**): فصل المنطق عن I/O + فكّ تلوّث colors.h · Composition (PlayerEntity يحمل Player*، EnemyEntity يحمل optional<Enemy>) · HP/ضرر/كرت/درع حقيقي · vector أعداء + 10 أنواع · XP عند القتل · شاشة حقيبة (I) · شاشة ترقية (LEVEL_UP) · loot pickups · Quick Wins (Enemy::Update، Mount::rest، InventorySystem، Tilemap SPIKE/DOOR).
- **مراجعة سب-إيجنتس نهائية تمّت** وصُلّحت أخطاؤها (destructor للـ EquipmentSystem، تطبيق بونص الدرع، تحرير pickups عند الإغلاق).
- مُنجَز (Backlog حركة/إحساس + بوس): **Dash** (i-frames، air-dash مرة) · **Wall cling + jump** · **Checkpoints** (respawn يحفظ التقدّم) · **Juice** (screen shake + hit-stop + i-frames بعد الضرب) · **البوس الأول "The First Corruption"** (مرحلتان، هجمات متلغرفة، شريط HP). كل وحدة: سب-إيجنت ينفّذ → أراجع وأصلّح → بناء نظيف → commit.
- مُنجَز (أخطار/أبواب): **أضرار الـ spikes** (ضرر + i-frames + ارتداد لآخر أرض آمنة، والـ dash يعبر) و**الانتقال عبر الـ doors**.
- مُنجَز (دفعة "كمّلهن كلهن" — كلها كود صافي بدون أصول خارجية): **الصوت** (SFX + موسيقى مولّدة برمجياً عبر `tools/gen_sfx.py`، AudioManager، no-op آمن بدون جهاز صوت) · **Settings** (أصوات/fullscreen، محفوظة بـ settings.cfg) · **Focus/شفاء** (SOUL يتجمّع بالضرب، شحن لتشفي) · **Save/Load** (auto-save بالـ checkpoint + Continue بالقائمة) · **منطقة Misty Hollow (Transition)** كمنطقة ثالثة حقيقية + تقدّم أبواب ثلاثي (Surface→Hollow→Corrupted) + موسيقى/ضباب خاص.
- **التوثيق الشامل:** انظر [DOCUMENTATION.md](DOCUMENTATION.md).
- **الـ Backlog المتبقّي:** **الـ sprites + الأنيميشن** (الوحيد الي يحتاج فنان/أصول خارجية — ما ينولّد بالمحرك مثل الصوت) · محتوى إضافي (بوسات/مناطق أكثر). كل شي ثاني بالرودماب صار مُنجَز.
- البناء نظيف تماماً (0 تحذيرات). كل فيتشر مرفوع بـ commit منفصل على `ashen-depths`.

---

## 🦋 الرؤية V2 — تحويل لـ Hollow Knight / Sekiro على ثيمة الخطايا السبعة
**الهدف:** بناء **هيكل/بروتوتايب تحضيري** — أنظمة وdata-driven content جاهزة حتى المستخدم يلصق لاحقاً: القصة، الخريطة، الرسوم (sprites)، الأصوات النهائية. اللور: **السحر الأسود = الخطايا السبعة** هي مصدره، إضافة لعالم **مشرق** وعالم **مظلم**.

### قرارات تصميم مثبّتة
- **بدون leveling/XP** (شيل التلفيل حتى ما يصير اللاعب OP) — التقدّم عبر **چارمات** + قدرات مفتوحة بالقصة.
- **بدون جرعات علاج** — الشفاء **حصراً عبر SOUL** (Focus).
- **الباري بأسلوب Sekiro** (deflect + posture/stagger، نافذة دقيقة).
- **كل القدرات مقفولة وتنفتح بالقصة** (Dash, Jump, Wall-jump… وراء flags).
- **عملة** تسقط من الوحوش، الأقوى يذب أكثر؛ تُصرف بالمتاجر.
- **چارمات** بعدد notches محدود + شاشة تجهيز مخصّصة (مثل HK).
- **تحكّم قابل لإعادة التعيين (keymap)** + دعم أزرار الماوس.
- **حساسية/قفزة أهدأ** (قفز أضعف + momentum بدل حركة فورية).

### قائمة الفيتشرز (V2)
- [x] **Re-tune أساسي:** قفز أضعف (-1200→-1050) + momentum easing · شِيل leveling/XP/شاشة LEVEL_UP · شِيل الجرعات (الشفاء SOUL فقط). ✓
- [x] **Input abstraction:** نظام Action→binding (كيبورد+ماوس) عبر `InputMap` (primary+secondary)، شاشة CONTROLS لإعادة التعيين، محفوظ بـ settings.cfg. الضربة/الباري على الماوس افتراضياً، الجمب صار Space. ✓
- [x] **Ability gating:** `Abilities` (dash/wall-jump/pogo مقفولة بالبداية) · `PlayerEntity::can()` يبوّب القدرات بـ handleInput · فتح عند دخول منطقة (Hollow→Dash، Corrupted→Wall-Jump+Pogo) + بانر "NEW ABILITY" · محفوظ بالـ save. ✓
- [x] **Sekiro parry:** الديفلكت يبني posture للعدو (~40% كل ديفلكت، ≈3 يكسرها) · كسرها → STAGGER طويل (~2.4ث) + deathblow بضربة ×3 · شريط posture ذهبي + يتراجع لو ما تضغط. ✓
- [x] **أعداء V2:** `EnemyKind` (data-driven من جدول البذور): **FLYER** (دماغ بلا جاذبية يحوم ويغوص) · **HOPPER** (يقفز يلحكك HK-style) · **ARMORED** (درع أمامي يصد الضرب الأمامي، ينكسر بالـ deflect أو الـ pogo) + **كومبو** (ضربة متابعة أسرع). ✓
- [x] **عملة + اقتصاد:** drops حسب القوة (`3+maxHP/10`، بوس 100) · محفظة "Ash" بالـ HUD · محفوظة بالـ save. ✓
- [x] **چارمات:** `Charms.h` data-driven (6 چارمات placeholder) + notches (ميزانية 5) + شاشة CHARMS (زر C) · التأثيرات تنطبق عبر `applyCharms()` (ضرر/سول/سرعة/فوكس) · محفوظة بالـ save. ✓
- [x] **Boko = pogo bounce:** ضربة نزول (هوا + Down) ترتد فوك من تصير فوك عدو/بوس/أشواك (Hollow-Knight) + تجدّد air-dash.
- [x] **غرفة آمنة (Hub):** `hub.txt` بدون أعداء (منطقة 0، التقدّم Hub→Surface→Hollow→Corrupted يلتف) · NPCs (Wanderer لور + Charm Vendor) · حوار (DIALOGUE) · متجر (SHOP) يبيع چارمات بالـ Ash + الچارمات تنشرى قبل ما تنلبس (owned/price، محفوظ). ✓
- [x] **خريطة:** زر **M** + شاشة MAP (graph للمناطق الأربع، الحالية تنبض، غير المكتشفة "???") + minimap للمنطقة الحالية بموقع اللاعب · `areaVisited` محفوظ بالـ save. ✓
- [x] **انتقال بوابة (Portal):** الانتقال صار بالمشي داخل بلاطة 'D' و**dwell** (~0.55ث) بدل ضغط Up · Tilemap يخزّن `doors` · رسم بوابة دوّارة تتوهّج وتسحبك + شريط شحن "Entering portal...". ✓
- [x] **محتوى الخطايا السبعة (data-driven):** `Sins.h` جدول 7 خطايا (منطقة + بوس + عدو مميّز + Bright/Dark + لور + accent r/g/b) placeholder · شاشة Codex (Tab داخل MAP) تتصفّحهن مع لوحة تفاصيل. ✓
- [x] **توثيق مفصّل جداً (بدون إيموجي):** `DOCUMENTATION_V2.md` — يشرح كل نظام V2 بالتفصيل (الفنكشنات، المتغيرات، الترميزات، صيغ الحفظ/الإعدادات) بدون إيموجي + مؤشّر من DOCUMENTATION.md. ✓

**طريقة العمل لهذا التحوّل:** فيتشر-فيتشر + commit لكل وحدة. بعد كل فيتشر **أراقب التوكنز**: إذا قربت تخلص → أحفظ وأوكف وألخّص وين وصلنا. إذا الـ context window قرب يخلص → compact. أستخدم سب-إيجنتس فقط إذا الفيتشر ينعزل ويستاهل (مثل التوثيق المفصّل أو جداول البيانات)، وإلا أكمل inline (main.cpp وحدة كبيرة، التعديلات المتوازية تتعارض).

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

## 🐛 إصلاحات سريعة (Quick Wins) — ✅ كلها مُنجَزة
- [x] `Enemy::Update()` — الشرط المعكوس صار `if (isAlive)`.
- [x] `Mount::rest()` — تطبع بكل rest.
- [x] `InventorySystem::addItem()` — cast لإصلاح signed/unsigned.
- [x] `Tilemap` — `TileType` وُسّع بـ `SPIKE/DOOR` (وصارت حيّة لاحقاً).

---

## 🎯 Backlog — فيتشرز منصّات جديدة
- [x] **الصوت** (SFX + موسيقى) — مولّد برمجياً، بدون أصول خارجية
- [ ] **Sprites + Animation** — المتبقّي الوحيد (يحتاج فنان/أصول خارجية)
- [x] **i-frames** بعد ما تنضرب (Knockback للأعداء لسة)
- [x] **Checkpoints + نقاط إحياء**
- [x] **أخطار البيئة** (spikes ✓ ضرر+ارتداد؛ حفر تقتل لاحقاً)
- [x] **قدرات حركة** (Dash ✓ + Wall Jump ✓؛ Double Jump لسة)
- [x] **mechanic الشفاء / Focus**
- [x] **Screen Shake + Hit-stop**
- [x] **نظام Save/Load**
- [x] **Settings menu** (صوت + fullscreen)
- [x] استخدام theme الـ **TRANSITION** (Misty Hollow كمنطقة ثالثة)
- [x] **انتقال بين levels** عبر doors (يبدّل بين المستويين حالياً)

---

## 🛠️ طريقة العمل
- لغة الرد: **عربي عراقي**. فيتشر واحد لكل إشارة "go" (yes/يلة/كمل).
- بعد كل فيتشر: اشرح باختصار، حدّث `CHANGELOG.md` (الأحدث فوق)، ثم `commit` + `push` على `ashen-depths`.
- ابدأ بـ **Phase 0** قبل أي شي — بدونه باقي الـ phases تتعقّد.
- لما نخلص مهمة، علّم الـ checkbox `[x]` وحدّث سطر "الـ Phase الحالي" فوق.
