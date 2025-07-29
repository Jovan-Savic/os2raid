#  RAID Structure implementation for a multithreaded, time-sharing kernel for RISC-V ISA

## Uvod

Cilj ovog zadatka jeste implementacija dela sistema za organizaciju diskova. Sistem za
organizaciju diskova treba da obezbedi implementaciju RAID struktura. U sistemu može da
postoji više diskova koji se tretiraju kao jedan veliki logički disk sa ciljem poboljšanjem
performansi i povećanjem otpornosti na otkaze. Treba obezbediti mogućnost zamene
pokvarenog diska u toku rada sistema i oporavak od otkaza.

---

## Opšti zahtevi

### Odnos projekta i korisničke aplikacije

Tražene podsisteme treba realizovati na jeziku C. Korisničku aplikaciju, koja sadrži test
primere, prevesti nezavisno u konzolni program. U datoj aplikaciji biće prisutna i funkcija
main. Korisnička aplikacija će napraviti određeni broj procesa korišćenjem sistemskog poziva
fork. Korisnička aplikacija pristupa uslugama operativnog sistema jedino putem sistemskih
poziva.

### Razvojno okruženje

Detaljan opis xv6 operativnog sistema se može naći u knjizi na adresi (pristupljeno: 9.11.2023. godine)
https://pdos.csail.mit.edu/6.S081/2023/xv6/book-riscv-rev3.pdf

---

## Prvi deo (20 poena)

### Uvod

Operativni sistem može da se pokrene sa proizvoljnim brojem diskova i proizvoljnom
veličinom. Prilikom pravljenja operativnog sistema u make fajlu se podešava broj diskova i
njihova veličina. Maksimalni broj diskova u sistemu je 8 (ograničenje emulatora). Jedan disk
xv6 koristi za smeštanje korisničkih programa (protokol za pristup disku nije potrebno
menjati u rešenju), dok se ostali diskovi koriste za RAID strukturu. Svi diskovi koji se nalaze
u RAID strukturi su iste veličine.

### Disk za zamenu stranica

Opis datog interfejsa za pristup disku

Za potrebe zamene stranica studentima su date na raspolaganje funkcije pomoću kojih se
pristupa diskovima za zamenu stranica. Operacije koje su obezbeđene su:
- Upis jednog (i samo jednog) bloka na disk; zadaje se redni broj diska (broj od 1 do 7),
redni broj bloka (blokovi su numerisani počev od 0); podaci za upis se čitaju sa
zadatog mesta u memoriji (memorija se ne dealocira u funkciji;
- Čitanje jednog (i samo jednog) bloka na disk; zadaje se redni broj diska (broj od 1 do
7), zadaje se redni broj bloka (blokovi su numerisani počev od 0); podaci se upisuju na
zadato mesto u memoriji (memorija se ne alocira u funkciji);

Transfer se vrši korišćenjem prekida. U toku trajanja operacije prenosa prekidi mogu biti
dozvoljeni. Operacija je blokirajuća dok se ne završi transfer.

Funkcije za pristup disku na jeziku C

Deklaracije datih funkcija date su u zaglavlju defs.h, a implementacija je u fajlu virtio_disk.c:

>void write_block(int diskn, int blkn, uchar* data);
>
>void read_block(int diskn, int blkn, uchar* data);

### RAID strukture

Sistem treba da sve diskove koji su na raspolaganju koristi za implementaciju RAID strukture.
Potrebno je podržati sledeće varijante: RAID0, RAID1 i RAID0+1. RAID struktura treba da ima sledeće sistemske pozive:

- Inicijalizacija RAID strukture; zadaje se varijanta RAID strukture; ova operacija pored inicijalizacija struktura podataka u memorije, zapisuje i trajne informacije na diskovima tako da se između dva pokretanja operativnog sistema se svi podaci iz RAID strukture ne izgube;

- Upis jednog (i samo jednog) bloka na disk, redni broj bloka (blokovi su numerisani počev od 0); podaci za upis se čitaju sa zadatog mesta u memoriji (memorija se ne dealocira u funkciji;

- Čitanje jednog (i samo jednog) bloka na disk; zadaje se redni broj bloka (blokovi su numerisani počev od 0); podaci se upisuju na zadato mesto u memoriji (memorija se ne alocira u funkciji);

- Označavanje jednog diska kao pokvarenog; zadaje se redni broj diska (broj od 1 do 7); dok je disk pokvaren, sistem treba da omogući funkcionisanje RAID strukture ako je to moguće za dati tip RAID strukture;

- Označavanje jednog diska kao popravljenog; zadaje se redni broj diska (broj od 1 do 7); operacija ima efekta samo ako je popravljen disk koji je prethodno bio pokvaren; popravljen disk nema nikakve smislene podatke, pa sistem treba da povrati podatke koji su uništeni;

- Dohvatanje informacija o RAID strukturi; zadaju se lokacije na koje treba smesiti informacije o maksimalnom broju logičkih blokova koji su mogu koristi za smeštanje podataka (ne uključujući redundantne blokove), veličini bloka u bajtovima i broju diskova u RAID strukturi;

- Brisanje RAID strukture; nakon ove operacije RAID struktura se više ne može koristi
i podaci na diskovima ne treba više da budu validni;Svi sistemski pozivi vraćaju vrednost 0 u slučaju uspeha, a negativnu vrednost u slučaju greške.


Interfejs sistemskih poziva za pristup RAID strukturi na jeziku C je:

```
enum RAID_TYPE {RAID0, RAID1, RAID0_1, RAID4, RAID5};

int init_raid(enum RAID_TYPE raid);

int read_raid(int blkn, uchar* data);

int write_raid(int blkn, uchar* data);

int disk_fail_raid(int diskn);

int disk_repaired_raid(int diskn);

int info_raid(uint *blkn, uint *blks, uint *diskn);

int destroy_raid();
```

## Drugi deo (10 poena)

### Uvod

Cilj drugog dela projekta jeste da se obezbedi dodatne varijante RAID strukture i funkcionisanje RAID strukture kojoj pristupaju konkurentni procesi. Rešenje treba da uključi RAID4 i RAID5 varijante. Svi sistemski pozivi vezani za RAID strukturu treba da budu bezbedni za pristup iz više konkurentnih procesa.


