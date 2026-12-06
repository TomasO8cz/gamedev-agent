# Instalace CLAUDE OS

Dva postupy: nejdřív bezpečné vyzkoušení ve **VirtualBoxu** (nic na počítači
nemění), potom instalace jako **druhý systém vedle Windows**.

Potřebujete soubor `claude-os-0.9.0-full-amd64.iso` (asi 2 GB) a jeho
kontrolní součet `claude-os-0.9.0-full-amd64.iso.sha256`. Ověření ve Windows
(PowerShell):

```powershell
Get-FileHash .\claude-os-0.9.0-full-amd64.iso -Algorithm SHA256
```

Výsledek musí odpovídat číslu v souboru `.sha256`.

---

## 1. Vyzkoušení ve VirtualBoxu

1. Nainstalujte **VirtualBox 7** z <https://www.virtualbox.org/>.
2. Virtuální počítač vytvoří skript (UEFI se Secure Boot, 4 jádra, 8 GB RAM,
   grafika VMSVGA s 3D, virtuální disk 60 GB). Na disky počítače nesahá,
   jen vytvoří nový soubor virtuálního disku:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\host\create-virtualbox-vm.ps1 -Iso C:\Cesta\claude-os-0.9.0-full-amd64.iso
   ```

   Ručně: Nový → Typ Linux, Ubuntu (64-bit) → 8192 MB, 4 CPU → zapnout
   **EFI** → disk 60 GB → Displej: VMSVGA, 256 MB, zapnout 3D akceleraci →
   Úložiště: připojit ISO.
3. Spusťte VM a v nabídce vyberte **Try or Install CLAUDE OS**. Naběhne živé
   prostředí s plochou.
4. Na ploše je ikona **Nainstalovat CLAUDE OS**. Ve VM zvolte **Vymazat disk**
   (maže se jen virtuální disk).
5. Po instalaci restartujte; VirtualBox ISO sám odpojí, případně ho odpojte
   v Nastavení → Úložiště.

Ve VM nefunguje ovladač NVIDIA (VM grafickou kartu nevidí) a výkon her je
omezený. Vše ostatní se dá vyzkoušet.

---

## 2. Druhý systém vedle Windows (dual boot)

Postup je bezpečný, pokud dodržíte přípravu. Instalátor nic nemaže, dokud
v posledním kroku nepotvrdíte souhrn.

### Příprava ve Windows

1. **Záloha** důležitých souborů na externí disk nebo do cloudu.
2. **BitLocker**: Nastavení → Soukromí a zabezpečení → Šifrování zařízení
   (nebo Ovládací panely → BitLocker). Pokud je zapnutý, zvolte
   **Pozastavit ochranu** a poznamenejte si obnovovací klíč.
3. **Rychlé spuštění vypnout**: Ovládací panely → Možnosti napájení →
   Nastavit tlačítka napájení → Změnit nastavení, která nejsou k dispozici →
   odškrtnout **Zapnout rychlé spuštění**. Jinak zůstává oddíl Windows
   „zamčený“ a jeho zmenšení může selhat.
4. **Místo**: CLAUDE OS potřebuje aspoň **40 GB**, pro hry doporučeno
   **100 GB a víc**. Instalátor oddíl Windows sám zmenší; volné místo
   ve Windows musí být větší.
5. **USB disk** (8 GB+, bude smazán): stáhněte **Rufus** (<https://rufus.ie>),
   vyberte ISO, Schéma oddílů **GPT**, Cílový systém **UEFI**, zapisovat
   v režimu **ISO** (nebo DD, pokud se Rufus zeptá a ISO nenaběhne).

### Nastavení BIOSu (ASUS TUF GAMING B550M-PLUS WIFI II)

Při startu mačkejte **Delete** (nebo F2) → Advanced Mode (F7):

- **Boot → CSM**: **Disabled** (čisté UEFI).
- **Boot → Secure Boot**: může zůstat zapnutý (OS type: Windows UEFI mode).
  CLAUDE OS startuje přes podepsaný shim.
- Jednorázový výběr disku pro start: při startu **F8** → vyberte
  „UEFI: <název USB>“.

### Instalace

1. Nabootujte z USB → **Try or Install CLAUDE OS**.
2. Na ploše zvolte jazyk ve Vítejte (Čeština) a spusťte **Nainstalovat
   CLAUDE OS**.
3. Jazyk, umístění (Europe/Prague), klávesnice (Czech).
4. **Oddíly** – vyberte disk s Windows a zvolte **Nainstalovat vedle**
   (Install alongside). Posuvníkem rozdělte místo mezi Windows a CLAUDE OS.
   - Stávající EFI oddíl Windows se použije, nic se v něm nemaže; přidá se
     jen složka `EFI/ubuntu`.
   - Pokud máte pro CLAUDE OS **samostatný disk**, zvolte ten disk a
     **Vymazat disk** – Windows na druhém disku zůstanou nedotčené.
   - Nikdy nevolte „Vymazat disk“ na disku s Windows.
5. Uživatel a heslo → **Souhrn**: zkontrolujte, že se u disku s Windows
   píše jen „Zmenšit oddíl“ (nikoli „Smazat“). Teprve potom **Instalovat**.
6. Restart a vytažení USB.

### Po instalaci

- Při startu se objeví **nabídka** (10 s): **CLAUDE OS** nebo **Windows Boot
  Manager**. Výchozí je CLAUDE OS; pořadí lze změnit v BIOSu (Boot Option
  Priorities).
- Čas: CLAUDE OS se přizpůsobí Windows (hodiny v místním čase), oba systémy
  ukazují správný čas.
- **Grafika RTX 4060**: monitor zapojte do grafické karty. Po prvním
  přihlášení otevřete **Nastavení → Grafické ovladače → Nainstalovat
  doporučený ovladač** (potřebuje internet, kabel funguje hned), potom
  restart. S ovladačem NVIDIA fungují hry, 144+ Hz a G-SYNC/VRR.
- Pokud po instalaci ovladače zůstane černá obrazovka: v nabídce při startu
  zvolte **CLAUDE OS (safe graphics)** a ovladač odeberte (Nastavení →
  Grafické ovladače → Odebrat). Podrobně v `recovery/README.md`.
- BitLocker ve Windows po prvním startu znovu zapněte (Obnovit ochranu).

### Odinstalace (návrat jen k Windows)

Ve Windows: Správa disků → smazat oddíl CLAUDE OS (ext4) a rozšířit oddíl
Windows. V BIOSu nastavte jako první **Windows Boot Manager**. Volitelně
smazat složku `EFI\ubuntu` z EFI oddílu (`mountvol S: /S` jako správce).

---

Známá omezení: `documentation/KNOWN_ISSUES.md` (instalace vedle Windows
zatím nebyla vyzkoušena na skutečném počítači, KI-25).
