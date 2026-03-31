# 🐍 Snake AI: Cesta k osvícení (Q-Learning na Amize)

Vítej, udatný programátore! Tento projekt je unikátním spojením klasické arkádové hry **Snake** a moderní umělé inteligence, běžící na legendární platformě **Commodore Amiga**. Náš had se nespoléhá na pevně daný kód, ale učí se ze svých vlastních chyb a úspěchů.

## 🏰 O čem tento quest je?

Program zobrazuje tři okna:
1.  **Snake Q-Learning Battle:** Bojiště, kde had bojuje o přežití a jablka.
2.  **Historie:** Mrak zkušeností, kde každá bílá tečka vypráví příběh jedné epizody.
3.  **Graf učení (Avg 50):** Klidná řeka poznání, která ukazuje průměrný pokrok hada za posledních 50 her.

## 🧙‍♂️ Magie Q-Learningu

Namísto složitých neuronových sítí používáme **Q-Tabulku** (Tabulku Osudu). Je to paměť, kde si had ukládá "hodnotu" (Q-value) každého činu v každé situaci.

### Jak had vidí svět (Stavový prostor)
Funkce `GetState()` transformuje okolí hada do 6-bitového čísla (0-63):
*   **3 bity pro překážky:** Vidí had zeď/tělo vlevo, před sebou nebo vpravo?
*   **3 bity pro jídlo:** Je jablko vlevo, vpravo nebo před hadem?

```c
// Ukázka z kódu: Skládání stavu (State Encoding)
if (IsObstacle(vlevo)) state |= 1;
if (IsObstacle(vpredu)) state |= 2;
if (IsObstacle(vpravo)) state |= 4;
if (jidlo_vlevo) state |= 8;
if (jidlo_vpravo) state |= 16;
if (jidlo_vpredu) state |= 32;
```

### Učení (Bellmanova rovnice v Amiga C)
Pokaždé, když had udělá krok, upravíme jeho znalost v `q_table` podle toho, jakou dostal odměnu. Používáme k tomu princip zpětnovazebního učení:

```c
// Jádro učení v UpdateAI()
LONG target = (LONG)reward + ((LONG)GAMMA * max_next_q / 256);
LONG error = target - q_table[state][action];
q_table[state][action] += (WORD)(ALPHA * error / 256);
```

*   **Reward (Odměna):** +500 za jablko, -500 za smrt, +10 za směr k jídlu, -1 za každý krok.
*   **Gamma (Zřetel na budoucnost):** Určuje, jak moc hada zajímá budoucí zisk.
*   **Alpha (Rychlost učení):** Jak moc jedna nová zkušenost přepíše ty staré.

### Strategie Epsilon-Greedy
Had není jen tupý stroj. Díky proměnné `EPSILON` (nastaveno na 10 %) občas udělá náhodný pohyb. Tomu říkáme **průzkum** (Exploration) – hledá, zda neexistuje ještě lepší cesta, než kterou už zná.

## 📜 Anatomie hrdiny (Důležité proměnné a funkce)

*   `q_table[64][3]`: Mozek hada. Tabulka o 64 situacích a 3 možných akcích.
*   `UpdateAI()`: Hlavní smyčka rozhodování. Tady se had koukne do tabulky, rozhodne se (nebo zariskuje) a pak se poučí z výsledku.
*   `ResetGame()`: Restart epizody, uložení statistik a vyčištění bojiště.
*   `Render*()`: Funkce, které kreslí grafiku přímo do RastPortů Amigy s využitím `graphics.library`.
*   `turbo_mode`: Přepíná se klávesou **'T'**. Vypne animace a nechá procesor 68000 pracovat na plný výkon pro bleskové učení.

## 🚀 Budoucí výpravy (Možná vylepšení)

Ačkoliv je náš had již nyní velmi schopný, existují další questy, které by ho mohly učinit ještě mocnějším:
1.  **Zápis do kronik:** Implementovat ukládání a načítání `q_table` na disk (např. `brain.dat`), aby had nezapomněl své zkušenosti po vypnutí Amigy.
2.  **Lepší zrak:** Přidat více senzorů (např. vzdálenost k překážkám pomocí ray-castingu), což by ale vyžadovalo větší Q-tabulku.
3.  **Využití Blitteru:** Pro vykreslování hada použít hardwarové Boby (Blitter Objects) pro plynulejší grafiku i na pomalejších Amigách.
4.  **Hluboké učení:** Pokusit se o implementaci jednoduché vícevrstvé sítě (Neural Network), pokud by byl k dispozici koprocesor 68881/2.

Vytvořeno s úsměvem a láskou k platformě Amiga.
*Ser Amík z Comodorie*
