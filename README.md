# Ounce2NX Thai Overlay (`Ounce2NX-Thai.ovl`)

Tesla / Ultrahand Overlay สำหรับ **Nintendo Switch (Atmosphère)** ใช้เปิด-ปิดภาษาไทยทางการ (`language = th`) ให้เกม Nintendo Switch 2 ที่รันผ่าน **Ounce2NX** บน Switch 1 ได้ทุกเกมจากหน้าเครื่อง โดยไม่ต้องมานั่งแก้ไขไฟล์ `game.ini` ทีละเกมบนคอมพิวเตอร์

> **English Summary:** A Tesla / Ultrahand Overlay for Nintendo Switch (Atmosphère) that automatically manages `language = th` in `sdmc:/switch/ounce2nx/games/*/game.ini` so Switch 2 titles running via **Ounce2NX** launch in official Thai on Switch 1 (which does not natively expose the Switch 2 `Thai/English` system language menu).

---

## ภาพตัวอย่าง (Screenshot)

<p align="center">
  <img src="images/overlay-preview.jpg" alt="Ounce2NX Thai Overlay Screenshot" width="75%" />
</p>

---

## คุณสมบัติหลัก (Features)
- **Auto Thai on Open (ค่าเริ่มต้น = `ON`):** แค่ลง `.ovl` แล้วเปิด Overlay ขึ้นมา 1 ครั้ง ระบบจะสแกน `sdmc:/switch/ounce2nx/games/*/game.ini` และเติม `language = th` ให้ทุกเกมที่ยังไม่ได้ตั้งค่าโดยอัตโนมัติ
- **สลับทีละเกม (`Thai (th)` ↔ `Default`):** เลือกเปิดหรือปิดภาษาไทยเฉพาะเกมได้ทันที พร้อมบันทึกเกมที่ผู้ใช้สั่งปิดไว้ใน `sdmc:/config/Ounce2NX-Thai/config.ini` เพื่อไม่ให้ Auto-Apply เขียนทับคืน
- **ควบคุมทั้งหมดในคลิกเดียว:** มีปุ่ม `Apply Thai to ALL Games` และ `Reset ALL to Default`
- **ปลอดภัยต่อไฟล์ `game.ini`:** แก้เฉพาะบรรทัด `language` เท่านั้น คงบรรทัด `patch = ...`, `code = ...`, `option = ...` และคอมเมนต์เดิมครบ 100% พร้อมบันทึกแบบ Atomic Write

---

## สิ่งที่ต้องมี (Requirements)
1. เครื่อง Nintendo Switch ที่รัน **Atmosphère**
2. ติดตั้ง **Ultrahand Overlay** หรือ **Tesla Menu + `nx-ovlloader`**
3. เกม Switch 2 ที่รันผ่าน **Ounce2NX** อยู่ใน `sdmc:/switch/ounce2nx/games/<ชื่อเกม>/game.ini` *(และตัวเกม/อัปเดตนั้นต้องมีไฟล์ภาษาไทยทางการอยู่ภายใน เช่น Donkey Kong Bananza เวอร์ชันที่มีแพตช์ภาษาไทย)*

---

## วิธีติดตั้ง (Installation)
1. ดาวน์โหลดไฟล์ `Ounce2NX-Thai-Overlay-v1.0.0.zip` หรือ `Ounce2NX-Thai.ovl` จากหน้า **[Releases](https://github.com/supakiat2018/Ounce2NX-Thai-Overlay/releases)**
2. แตกไฟล์ `.zip` ลงที่ Root ของ SD Card หรือคัดลอกไฟล์ `.ovl` ไปวางที่:
   ```text
   sdmc:/switch/.overlays/Ounce2NX-Thai.ovl
   ```

---

## วิธีใช้งาน (How to Use)
1. **อยู่ที่หน้า Home ของ Switch (ก่อนเข้าเกม)**
2. กดปุ่มลัดเปิดเมนู **Ultrahand / Tesla** *(ค่าเริ่มต้นคือ `L + D-Pad ลง + กดอนาล็อกขวา (R3)`)*
3. เลือก **`Ounce2NX Thai`**
4. ทันทีที่เปิดหน้า Overlay ขึ้นมา โหมด **`Auto Thai on Open` (`ON`)** จะสแกนและเติม `language = th` ให้ทุกเกมใน `sdmc:/switch/ounce2nx/games/` โดยอัตโนมัติ (จะเห็นด้านหลังชื่อเกมขึ้น **`Thai (th)`**)
5. หากต้องการปรับเอง:
   - **`Auto Thai on Open`** — สลับเปิด/ปิดการเติม `language = th` อัตโนมัติเวลาเปิด Overlay
   - **`Apply Thai to ALL Games`** — กด `A` เพื่อเปิด `Thai (th)` ให้ทุกเกมพร้อมกัน
   - **`Reset ALL to Default`** — กด `A` เพื่อลบ `language = th` ออกจากทุกเกมกลับเป็นค่าเดิม
   - **รายชื่อเกมด้านล่าง** — กด `A` เพื่อสลับ **`Thai (th)` ↔ `Default`** ทีละเกม
6. กด **`B`** ปิด Overlay แล้ว **ค่อยกดเข้าเกม**

> **หมายเหตุสำคัญ:**
> - **ทำแค่ครั้งเดียวพอ:** ค่า `language = th` ถูกบันทึกถาวรใน `game.ini` บน SD Card แล้ว รีบูตเครื่องก็ยังเป็นภาษาไทยอยู่ (เปิด Overlay อีกทีเฉพาะตอนลงเกม Switch 2 ใหม่เพิ่ม หรือตอนอยากสลับกลับเป็น `Default`)
> - **หากกดสลับตอนเปิดเกมค้างอยู่:** ให้กดปิดเกม (`Home` → `X` → `Close`) แล้วเปิดเข้าเกมใหม่ 1 รอบเพื่อให้เกมอ่านค่าภาษาใหม่

---

## หลักการทำงาน (How It Works)
เกม Switch 2 ที่รองรับเมนู `Thai/English` จะเรียก API `nn::oe::GetDesiredLanguage()` เพื่อรับรหัสภาษา 2 ตัวอักษร `"th"` จากระบบ แต่ Switch 1 ไม่มีตัวเลือก `Thai/English` ใน System Settings  
ตัวห่อ **Ounce2NX** รองรับคีย์ `language = th` ใน `game.ini` เพื่อดักและส่งค่า `"th"` ให้ตัวเกมแทนค่าจากเครื่อง Switch 1 ทำให้ตัวเกมโหลดฟอนต์และไฟล์ภาษาไทยทางการได้โดยอัตโนมัติ

---

## วิธีคอมไพล์จากซอร์สโค้ด (Building from Source)
ต้องมี **devkitPro** (`devkitA64` + `libnx`):

```bash
export DEVKITPRO=/opt/devkitpro
export PATH="$DEVKITPRO/tools/bin:$DEVKITPRO/devkitA64/bin:$PATH"
make
```

ไฟล์ที่ได้คือ `Ounce2NX-Thai.ovl`

---

## Credits & License
- **[WerWolv/libtesla](https://github.com/WerWolv/libtesla)** — Tesla Overlay Library (GNU GPLv2)
- **[traumzip/Ounce2NX](https://github.com/traumzip/Ounce2NX)** — Compatibility runtime for Switch 2 titles on Switch 1
- Distributed under **GNU General Public License v2.0** (see [`LICENSE`](LICENSE)).
