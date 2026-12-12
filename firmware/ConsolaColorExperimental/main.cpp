#include <Arduino.h>
#include <SPI.h>
#include <I2S.h>
#include <math.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <pico/time.h>
#include <hardware/gpio.h>
#include <pico/mutex.h>
#pragma GCC optimize ("O3")
#define ENABLE_SOUND 0
#define PEANUT_GB_12_COLOUR 1
#define PEANUT_FULL_GBC_SUPPORT 1
#define RGB555_TO_RGB444(c) ((((c)>>3)&0x0f00)|(((c)>>2)&0x00f0)|(((c)>>1)&0x000f))
#include "peanut_gb.h"
#include "direction_priority.h"
#include "color_demo.h"
static constexpr uint8_t JOYPAD_A=0x01, JOYPAD_B=0x02, JOYPAD_SELECT=0x04, JOYPAD_START=0x08;
static constexpr uint8_t JOYPAD_RIGHT=0x10, JOYPAD_LEFT=0x20, JOYPAD_UP=0x40, JOYPAD_DOWN=0x80;

// Cableado probado de la consola; SD y TFT comparten SPI1.
static Adafruit_ILI9341 tft(&SPI1, 14, 13, 15);
static constexpr int SD_CS = 16;
static constexpr uint16_t BG = 0x0841;
struct Button {
  const char *name;
  uint8_t pin;
  bool raw, down, event, blocked;
  uint32_t changed;
  bool disabled;
};
enum {UP, DOWN, LEFT, RIGHT, A, B, X, Y, L, R, START, SELECT, VP, VM, NKEYS};
static Button keys[NKEYS] = {
  {"UP",6}, {"DOWN",5}, {"LEFT",4}, {"RIGHT",7},
  {"A",2}, {"B",1}, {"X",0}, {"Y",3}, {"L",22}, {"R",21},
  {"START",27}, {"SELECT",26}, {"VOL+",8}, {"VOL-",9}
};
static bool faultyButton(int i) {return i==A || i==Y;}
enum Mode {HOME, NO_CARD, MENU, TEST, GAME, ERROR_SCREEN, CONTROLS};
static Mode mode = HOME;
static int homeSelected = 0;
static String romPaths[32];
static int romCount = 0, selected = 0;
static gb_s gb;
static uint8_t *rom = nullptr;
static size_t romBytes = 0;
// Larger cartridges stay on SD; bank zero is pinned, other banks use LRU.
static constexpr size_t BANK_BYTES=16*1024, CACHE_BANKS=12;
// Fixed storage avoids requiring a contiguous 192 KiB heap allocation.
// HOME uses its first 153600 bytes for animation; GAME uses it for ROM banks.
alignas(4) static uint16_t sharedStorage[CACHE_BANKS*BANK_BYTES/sizeof(uint16_t)];
static_assert(sizeof(sharedStorage)>=320*240*sizeof(uint16_t),"Menu buffer capacity");
static_assert(sizeof(sharedStorage)>=sizeof(colorDemo),"Demo buffer capacity");
class MenuCanvas : public GFXcanvas16 {
public:
  MenuCanvas() : GFXcanvas16(320,240,false) {buffer=sharedStorage;}
};
auto_init_mutex(sharedSpiMutex);
static File romFile;
static bool streamedRom=false;
static uint16_t bankTags[CACHE_BANKS];
static uint32_t bankAge[CACHE_BANKS], bankClock=0;
static uint16_t lastRomBank=0xffff;
static int lastRomSlot=0;
static uint8_t cartRam[128 * 1024];
static size_t saveBytes = 0;
static bool ramDirty = false, emulationError = false;
static String savePath;
static uint32_t lastSave = 0, exitSince = 0, lastTest = 0;
static uint32_t lastRtcTick=0;
static uint32_t renderedColorLines=0;
static uint16_t seenColorPalettes=0;
static repeating_timer_t buttonTimer;
static volatile bool inputLevels[NKEYS];
static bool previousSamples[NKEYS];
static volatile uint16_t sampleCounts[NKEYS];
static volatile uint32_t inputSampleTicks=0,lastInputSampleUs=0;
static volatile uint16_t filteredButtonMask=0;
static DirectionPriority directionPriority;
static volatile uint8_t priorityDirectionMask=0;
static volatile uint8_t acceptedDirectionMask=0;
struct DirectionTrace {uint32_t ms;uint8_t state;};
static volatile DirectionTrace directionTrace[512];
static volatile uint32_t traceCounts[3][4];
static volatile uint32_t traceTicks=0,traceDropped=0;
static volatile uint16_t traceLength=0;
static volatile uint8_t tracePrevious=255;
static volatile bool tracingDirections=false;
static uint32_t videoFrame=0;
static uint32_t lastCapturedFrame=0;
static uint8_t diagnosticPad=0xff;
static uint32_t diagnosticPadUntil=0;
static uint32_t benchmarkStart=0, nextFrameUs=0, bankMisses=0;
static uint64_t bankReadUs=0, emulationUs=0;
static bool fastRendering=true, displayEnabled=true;
static uint32_t displayUs=0;
static bool sampleButtons(repeating_timer_t *) {
  ++inputSampleTicks;lastInputSampleUs=micros();
  const uint32_t physicalLevels=gpio_get_all();
  uint16_t updatedMask=0;
  for(int i=0;i<NKEYS;++i) {
    bool pressed=!(physicalLevels&(1u<<keys[i].pin));
    if(pressed!=previousSamples[i]) {previousSamples[i]=pressed;sampleCounts[i]=1;}
    else if(sampleCounts[i]<1000) ++sampleCounts[i];
    // Preserve the longer fault filter on the crossed direction pair.
    const uint16_t threshold=(i==UP || i==RIGHT || i==A || i==Y) ? (pressed ? 120 : 60) : 15;
    if(sampleCounts[i]>=threshold) inputLevels[i]=pressed;
    if(inputLevels[i]) updatedMask|=1u<<i;
  }
  filteredButtonMask=updatedMask;
  uint8_t directionInputs=((updatedMask&(1u<<UP)) ? 1 : 0) | ((updatedMask&(1u<<RIGHT)) ? 2 : 0);
  priorityDirectionMask=directionPriority.step(directionInputs);
  if(tracingDirections) {
    uint8_t raw=((physicalLevels&(1u<<6)) ? 0 : 1) | ((physicalLevels&(1u<<7)) ? 0 : 2);
    uint8_t filtered=((updatedMask&(1u<<UP)) ? 1 : 0) | ((updatedMask&(1u<<RIGHT)) ? 2 : 0);
    uint8_t accepted=acceptedDirectionMask;
    ++traceCounts[0][raw];++traceCounts[1][filtered];++traceCounts[2][accepted];
    uint8_t packed=raw|(filtered<<2)|(accepted<<4);
    if(packed!=tracePrevious) {
      tracePrevious=packed;
      if(traceLength<512) {
        directionTrace[traceLength].ms=traceTicks;
        directionTrace[traceLength].state=packed;++traceLength;
      } else ++traceDropped;
    }
    ++traceTicks;
  }
  return true;
}

static void text(int x, int y, const char *s, uint16_t color = ILI9341_WHITE, int size = 1) {
  tft.setTextSize(size); tft.setTextColor(color); tft.setCursor(x,y); tft.print(s);
}
static void message(const char *title, const char *body) {
  tft.fillScreen(BG); text(10,12,title,ILI9341_CYAN,2);
  text(10,55,body); Serial.println(title); Serial.println(body);
}
static void cardText(Adafruit_GFX &surface, int x, int y, const char *label, uint16_t color, int size=1) {
  surface.setTextWrap(false);surface.setTextSize(size);surface.setTextColor(color);
  surface.setCursor(x,y);surface.print(label);
}
static uint16_t homeBlue(int screenY) {
  int amount=constrain(239-screenY,0,239);
  return (uint16_t)(((16*amount/239)<<5)|(31*amount/239));
}
static void homeBackground(Adafruit_GFX &surface, int y, int height, int screenY) {
  for(int row=0;row<height;++row) surface.drawFastHLine(0,y+row,320,homeBlue(screenY+row));
}
static void homeArrow(Adafruit_GFX &surface, int x, int y, int direction, uint16_t color) {
  surface.drawFastHLine(x-7,y,15,color);
  int tip=x+direction*7;
  surface.drawLine(tip,y,tip-direction*5,y-5,color);
  surface.drawLine(tip,y,tip-direction*5,y+5,color);
}
static void homeCard(Adafruit_GFX &surface, int option, int x, int y) {
  const uint16_t accent=0x045F;
  surface.fillRoundRect(x+12,y+2,296,132,12,0x0001);
  for(int row=0;row<116;++row) {
    int blue=18-16*row/115,green=8-8*row/115;
    surface.drawFastHLine(x+20,y+10+row,280,(green<<5)|blue);
  }
  surface.drawRoundRect(x+12,y+2,296,132,12,accent);
  surface.drawRoundRect(x+13,y+3,294,130,11,accent);
  surface.fillCircle(x+160,y+35,23,accent);
  if(option==0) {
    surface.fillRoundRect(x+146,y+30,28,10,2,ILI9341_BLACK);
    surface.fillRoundRect(x+155,y+21,10,28,2,ILI9341_BLACK);
  } else {
    for(int n=0;n<3;++n) {
      surface.drawRect(x+144+n*11,y+22,9,26,ILI9341_BLACK);
      surface.drawFastHLine(x+145+n*11,y+28,7,ILI9341_BLACK);
    }
  }
  const char *title=option==0 ? "BOTONES" : "BIBLIOTECA";
  const char *subtitle=option==0 ? "Botones y temperatura" : "Tus juegos de Game Boy Color";
  cardText(surface,x+160-(int)strlen(title)*6,y+69,title,ILI9341_WHITE,2);
  cardText(surface,x+160-(int)strlen(subtitle)*3,y+96,subtitle,ILI9341_WHITE);
  cardText(surface,x+106,y+116,"X / START: abrir",ILI9341_WHITE);
}
static void homePaint(Adafruit_GFX &surface, int option, int direction=0, int travel=0) {
  homeBackground(surface,0,240,0);
  cardText(surface,124,18,"INICIO",ILI9341_WHITE,2);
  surface.drawFastHLine(14,46,292,0x045F);
  homeCard(surface,option,-direction*travel,56);
  if(direction) homeCard(surface,1-option,direction*(320-travel),56);
  homeArrow(surface,23,203,-1,0x7DDF);homeArrow(surface,297,203,1,0x7DDF);
  int active=direction && travel>=160 ? 1-option : option;
  for(int n=0;n<2;++n) {
    if(n==active) surface.fillCircle(151+n*18,203,4,0x045F);
    else surface.drawCircle(151+n*18,203,3,0x0211);
  }
  homeArrow(surface,21,228,-1,0x7DDF);homeArrow(surface,43,228,1,0x7DDF);
  cardText(surface,59,225,"cambiar",ILI9341_WHITE);
  cardText(surface,166,225,"X/START: abrir",ILI9341_WHITE);
}
static void homeDraw() {
  mode=HOME;
  MenuCanvas frame;homePaint(frame,homeSelected);
  tft.drawRGBBitmap(0,0,frame.getBuffer(),320,240);
  Serial.printf("UI INICIO carrusel=1 buffered=full opcion=%d\n",homeSelected);
}
static void homeSlide(int direction) {
  MenuCanvas frame;
  constexpr int steps=6;
  for(int step=1;step<=steps;++step) {
    int travel=320*step*step*(3*steps-2*step)/(steps*steps*steps);
    homePaint(frame,homeSelected,direction,travel);
    tft.drawRGBBitmap(0,0,frame.getBuffer(),320,240);
  }
  homeSelected=1-homeSelected;
  Serial.printf("UI INICIO carrusel=1 buffered=full opcion=%d direccion=%d\n",homeSelected,direction);
}
static void readButtons() {
  const uint16_t snapshot=filteredButtonMask;
  const uint8_t prioritySnapshot=priorityDirectionMask;
  for (int i=0;i<NKEYS;++i) {
    auto &k=keys[i];
    k.event = false;
    bool physicalFiltered=snapshot&(1u<<i);
    k.raw=physicalFiltered;
    bool pressed=i==UP ? (prioritySnapshot&1) : (i==RIGHT ? (prioritySnapshot&2) : physicalFiltered);
    if(faultyButton(i)) k.disabled=true;
    if(k.disabled) {k.down=false;continue;}
    if (k.blocked) {
      if (!physicalFiltered && sampleCounts[i]>=300) { k.blocked = false; k.down = false; }
      continue;
    }
    if (pressed != k.down) {
      k.down = pressed; k.event = pressed;
      Serial.printf("%s %s GP%d\n", pressed ? "PULSADO" : "SUELTO", k.name, k.pin);
    }
  }
  acceptedDirectionMask=(keys[UP].down ? 1 : 0)|(keys[RIGHT].down ? 2 : 0);
}
static void beginDirectionTrace() {
  noInterrupts();tracingDirections=false;
  traceLength=0;traceTicks=0;traceDropped=0;tracePrevious=255;
  for(int stage=0;stage<3;++stage) for(int state=0;state<4;++state) traceCounts[stage][state]=0;
  tracingDirections=true;interrupts();
  Serial.println("TRACE_STARTED: 0 ninguno, 1 UP, 2 RIGHT, 3 ambos");
}
static void endDirectionTrace() {
  tracingDirections=false;
  Serial.printf("BEGIN_TRACE MS=%lu EVENTS=%u DROPPED=%lu\n",(unsigned long)traceTicks,(unsigned)traceLength,(unsigned long)traceDropped);
  for(int stage=0;stage<3;++stage) {
    Serial.printf("COUNTS %s NONE=%lu UP=%lu RIGHT=%lu BOTH=%lu\n",stage==0 ? "PHYSICAL" : (stage==1 ? "FILTERED" : "ACCEPTED"),(unsigned long)traceCounts[stage][0],(unsigned long)traceCounts[stage][1],(unsigned long)traceCounts[stage][2],(unsigned long)traceCounts[stage][3]);
  }
  for(int i=0;i<traceLength;++i) {
    uint8_t state=directionTrace[i].state;
    Serial.printf("DIRECTION MS=%lu PHYSICAL=%u FILTERED=%u ACCEPTED=%u\n",(unsigned long)directionTrace[i].ms,state&3,(state>>2)&3,(state>>4)&3);
  }
  Serial.println("END_TRACE");
}
static void controlsDraw() {
  mode=CONTROLS; tft.fillScreen(BG);
  text(14,12,"ANTES DE JUGAR",ILI9341_CYAN,2);
  String name=romPaths[selected].substring(romPaths[selected].lastIndexOf('/')+1);
  if(name.length()>46) name=name.substring(0,46);
  text(14,40,name.c_str(),0xFD4C);
  const char *lines[]={"CRUCETA       Mover / elegir", "UP / RIGHT    Solo una direccion", "La primera manda mientras se pulse", "X = A         B = B", "START/SELECT  Sus funciones normales", "START+SELECT  1s: guardar y salir", "Sin diagonal arriba-derecha"};
  for(int i=0;i<7;++i) text(14,65+i*17,lines[i]);
  text(14,195,"Pantalla completa. Sin audio.",0x9CF3);
  text(14,214,"X/START: jugar     B: biblioteca");
  text(14,229,"SELECT: revisar botones",ILI9341_YELLOW);
  Serial.println("UI CONTROLES ANTES DE JUGAR");
}
static void menuDraw() {
  tft.fillScreen(BG); text(14,12,"BIBLIOTECA",0xFD4C,2);
  text(14,39,"INICIO / BIBLIOTECA",0x9CF3);
  tft.setCursor(242,39); tft.printf("%d juegos",romCount);
  tft.drawFastHLine(14,52,292,0x31C7);
  int first = (selected/6)*6;
  for (int n=first; n<romCount && n<first+6; ++n) {
    String name = romPaths[n].substring(romPaths[n].lastIndexOf('/')+1);
    name.remove(name.lastIndexOf('.'));
    if (name.length()>40) name = name.substring(0,40);
    int y = 68+(n-first)*22;
    if (n==selected) tft.fillRoundRect(12,y-5,296,20,4,0x224A);
    text(19,y,n==selected ? ">" : " ",0xFD4C);
    text(32,y,name.c_str(),n==selected ? 0xFD4C : ILI9341_WHITE);
  }
  text(14,210,"UP/DOWN: elegir   X/START: jugar");
  text(14,226,"B o SELECT: volver al inicio",0x9CF3);
  Serial.printf("UI BIBLIOTECA juegos=%d seleccionado=%d\n",romCount,selected);
}
static void scanDir(const char *path) {
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) return;
  while (romCount < 32) {
    File f = dir.openNextFile();
    if (!f) break;
    String name = f.name();
    if (!f.isDirectory()) {
      String lower=name; lower.toLowerCase();
      if (lower.endsWith(".gbc")) {
        int slash = name.lastIndexOf('/');
        if (slash >= 0) name = name.substring(slash+1);
        romPaths[romCount++] = String(path) + (String(path)=="/" ? "" : "/") + name;
      }
    }
    f.close();
  }
  dir.close();
}
static bool mountCard() {
  digitalWrite(13,HIGH);
  if (!SD.begin(SD_CS, 12000000, SPI1)) {
    mode=NO_CARD;
    message("BIBLIOTECA", "No se detecta la microSD.\n\n  Apaga antes de insertar la tarjeta.\n\n  START/X: reintentar\n  B/SELECT: volver al inicio");
    return false;
  }
  romCount=0; selected=0;
  scanDir("/roms/gbc");
  Serial.printf("SD OK, juegos: %d\n",romCount);
  if (!romCount) { mode=NO_CARD; message("BIBLIOTECA VACIA", "Copia juegos .gbc en /roms/gbc\n\n  START/X: actualizar\n  B/SELECT: volver al inicio"); return false; }
  mode=MENU; menuDraw(); return true;
}
static uint8_t __not_in_flash_func(romRead)(gb_s *, uint_fast32_t addr) {
  if(addr>=romBytes || !rom) return 0xff;
  if(!streamedRom) return rom[addr];
  uint16_t bank=addr/BANK_BYTES;
  size_t offset=addr%BANK_BYTES;
  if(bank==0) return rom[offset];
  if(bank==lastRomBank) return rom[lastRomSlot*BANK_BYTES+offset];
  int slot=-1;
  for(size_t i=1;i<CACHE_BANKS;++i) if(bankTags[i]==bank) {slot=i;break;}
  if(slot<0) {
    slot=1;
    for(size_t i=1;i<CACHE_BANKS;++i) {
      if(bankTags[i]==0xffff) {slot=i;break;}
      if(bankAge[i]<bankAge[slot]) slot=i;
    }
    mutex_enter_blocking(&sharedSpiMutex);
    uint32_t readStart=micros(); ++bankMisses;
    if(!romFile.seek((uint32_t)bank*BANK_BYTES) ||
       romFile.read(rom+slot*BANK_BYTES,BANK_BYTES)!=(int)BANK_BYTES) {
      Serial.printf("Error SD leyendo banco ROM %u\n",bank);
      mutex_exit(&sharedSpiMutex);
      emulationError=true; return 0xff;
    }
    bankReadUs+=(uint32_t)(micros()-readStart);
    mutex_exit(&sharedSpiMutex);
    bankTags[slot]=bank;
  }
  bankAge[slot]=++bankClock;
  lastRomBank=bank; lastRomSlot=slot;
  return rom[slot*BANK_BYTES+offset];
}
static uint8_t __not_in_flash_func(ramRead)(gb_s *, uint_fast32_t addr) {
  return addr<sizeof(cartRam) ? cartRam[addr] : 0xff;
}
static void __not_in_flash_func(ramWrite)(gb_s *, uint_fast32_t addr, uint8_t value) {
  if (addr<sizeof(cartRam) && cartRam[addr]!=value) { cartRam[addr]=value; ramDirty=true; }
}
static void gbError(gb_s *, gb_error_e err, uint16_t addr) {
  Serial.printf("Error GB %d direccion %04x\n",(int)err,addr); emulationError=true;
}
static constexpr uint16_t rgb555to565(uint16_t c) {
  return ((c&0x7c00)<<1)|((c&0x03e0)<<1)|((c&0x0200)>>4)|(c&0x001f);
}
static_assert(rgb555to565(0x7c00)==0xf800 && rgb555to565(0x03e0)==0x07e0 && rgb555to565(0x001f)==0x001f && rgb555to565(0x7fff)==0xffff,"Conversion de color");
// Single framebuffer ownership: 0 free, 1 producer, 2 ready, 3 consumer.
// The consumer never touches a buffer while the emulator is writing it.
static uint16_t colorFrame[160*144];
static uint32_t frameState=0;
static bool displayRunning=false;
static uint32_t displayedFrames=0, lastDisplayMs=0;
static uint32_t displayGeneration=0, displayedPixels=0;
static uint32_t tileHashes[180];
static uint16_t changedTiles=0;

bool core1_separate_stack=true;
static void stopDisplay() {
  __atomic_store_n(&displayRunning,false,__ATOMIC_RELEASE);
  mutex_enter_blocking(&sharedSpiMutex);
  __atomic_store_n(&frameState,0u,__ATOMIC_RELEASE);
  mutex_exit(&sharedSpiMutex);
}
static void drawLine(gb_s *context, const uint8_t *pixels, uint_fast8_t line) {
  if(line>=144) return;
  static bool capturing=false;
  if(line==0) {
    uint32_t expected=0;
    capturing=__atomic_compare_exchange_n(&frameState,&expected,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE) || expected==1;
  }
  if(!capturing) return;
  ++renderedColorLines;
  static constexpr uint16_t palette[]={0xE7DA,0xAD55,0x632B,0x18C3};
  for(int x=0;x<160;++x) {
    colorFrame[line*160+x]=context->cgb.cgbMode ? rgb555to565(context->cgb.fixPalette[pixels[x]&63]) : palette[pixels[x]&3];
    if(context->cgb.cgbMode) seenColorPalettes|=1u<<((pixels[x]&63)>>2);
  }
  if(line==143) {capturing=false;__atomic_store_n(&frameState,2u,__ATOMIC_RELEASE);}
}
void setup1() {}
void loop1() {
  if(__atomic_load_n(&frameState,__ATOMIC_ACQUIRE)!=2) {delay(1);return;}
  mutex_enter_blocking(&sharedSpiMutex);
  uint32_t expected=2;
  if(!__atomic_compare_exchange_n(&frameState,&expected,3u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {mutex_exit(&sharedSpiMutex);return;}
  if(__atomic_load_n(&displayRunning,__ATOMIC_ACQUIRE)) {
    uint32_t start=micros();
    static uint32_t previousGeneration=0xffffffffu;
    const uint32_t generation=__atomic_load_n(&displayGeneration,__ATOMIC_ACQUIRE);
    uint32_t nextHashes[180];
    changedTiles=0;
    for(int ty=0;ty<18;++ty) for(int tx=0;tx<10;++tx) {
      uint32_t hash=2166136261u;
      for(int y=0;y<8;++y) for(int x=0;x<16;++x)
        hash=(hash^colorFrame[(ty*8+y)*160+tx*16+x])*16777619u;
      int tile=ty*10+tx;nextHashes[tile]=hash;
      if(hash!=tileHashes[tile]) ++changedTiles;
    }
    const bool fullFrame=generation!=previousGeneration || changedTiles>162;
    if(fullFrame || changedTiles) {
      uint16_t row[320];tft.startWrite();
      if(fullFrame) {
        tft.setAddrWindow(0,0,320,240);
        for(int y=0;y<240;++y) {
          const uint16_t *src=colorFrame+(((y+1)*144-1)/240)*160;
          for(int x=0;x<160;++x) row[x*2]=row[x*2+1]=src[x];
          tft.writePixels(row,320);
        }
        displayedPixels+=320*240;
      } else {
        for(int ty=0;ty<18;++ty) for(int tx=0;tx<10;++tx) {
          int tile=ty*10+tx;
          if(nextHashes[tile]==tileHashes[tile]) continue;
          int firstY=ty*8*240/144,lastY=(ty+1)*8*240/144;
          tft.setAddrWindow(tx*32,firstY,32,lastY-firstY);
          for(int y=firstY;y<lastY;++y) {
            const uint16_t *src=colorFrame+(((y+1)*144-1)/240)*160+tx*16;
            for(int x=0;x<16;++x) row[x*2]=row[x*2+1]=src[x];
            tft.writePixels(row,32);
          }
          displayedPixels+=32*(lastY-firstY);
        }
      }
      tft.endWrite();
    }
    memcpy(tileHashes,nextHashes,sizeof(tileHashes));previousGeneration=generation;
    displayUs+=(uint32_t)(micros()-start);
    ++displayedFrames;lastDisplayMs=millis();
  }
  __atomic_store_n(&frameState,0u,__ATOMIC_RELEASE);
  mutex_exit(&sharedSpiMutex);
}
static void saveGame() {
  if (!ramDirty || !saveBytes) return;
  mutex_enter_blocking(&sharedSpiMutex);
  File f=SD.open(savePath,"w");
  if (!f) {mutex_exit(&sharedSpiMutex); Serial.println("No se pudo guardar"); return; }
  size_t written=f.write(cartRam,saveBytes); f.flush(); f.close();
  mutex_exit(&sharedSpiMutex);
  if (written==saveBytes) { ramDirty=false; Serial.println("Partida guardada"); }
  else Serial.println("Guardado incompleto");
}
static void loadGame() {
  stopDisplay();
  message("CARGANDO JUEGO", "Leyendo ROM y partida... \nEspera un momento.");
  romFile.close(); streamedRom=false; lastRomBank=0xffff; bankClock=0;
   rom=nullptr; romBytes=0;
  romFile=SD.open(romPaths[selected],FILE_READ);
  File &f=romFile;
  if (!f) { mode=ERROR_SCREEN; message("ERROR", "No se puede abrir el juego. START: menu"); return; }
  size_t size=f.size();
  if (size<BANK_BYTES || size>8*1024*1024 || size%BANK_BYTES!=0) {
    f.close(); mode=ERROR_SCREEN;
    message("ROM NO ADMITIDA", "Game Boy / Color .gb o .gbc hasta 8 MB.\n  El archivo no tiene un tamano valido.\n\n  START: volver"); return;
  }
  streamedRom=size>CACHE_BANKS*BANK_BYTES;
  rom=reinterpret_cast<uint8_t*>(sharedStorage);
  size_t initialBytes=streamedRom ? BANK_BYTES : size;
  size_t read=f.read(rom,initialBytes); romBytes=size;
  if(!streamedRom) f.close();
  for(size_t i=0;i<CACHE_BANKS;++i) {bankTags[i]=0xffff;bankAge[i]=0;}
  bankTags[0]=0;
  if (read!=initialBytes) { f.close(); mode=ERROR_SCREEN; message("ERROR LECTURA SD", "START: volver"); return; }
  memset(cartRam,0xff,sizeof(cartRam));
  emulationError=false;
  gb_init_error_e result=gb_init(&gb,romRead,ramRead,ramWrite,gbError,nullptr);
  if (result!=GB_INIT_NO_ERROR) {
    f.close(); Serial.printf("gb_init error %d\n",(int)result); mode=ERROR_SCREEN;
    message("ROM INCOMPATIBLE", "START: volver"); return;
  }
  saveBytes=0;
  const size_t ramSizes[]={0,2048,8192,32768,131072,65536};
  uint8_t ramCode=romRead(&gb,0x149);
  if(gb.mbc==2) saveBytes=512;
  else if(gb.cart_ram && ramCode<6) saveBytes=ramSizes[ramCode];
  if(saveBytes>sizeof(cartRam)) saveBytes=0;
  String lowerPath=romPaths[selected];lowerPath.toLowerCase();
  savePath=lowerPath.endsWith(".gbc") ? romPaths[selected]+".sav" : romPaths[selected].substring(0,romPaths[selected].lastIndexOf('.'))+".sav";
  if (saveBytes) {
    File saved=SD.open(savePath,FILE_READ);
    if (saved) { saved.read(cartRam,saveBytes); saved.close(); }
  }
  gb_init_lcd(&gb,drawLine); gb.direct.frame_skip=false; videoFrame=0;diagnosticPadUntil=0;
  ramDirty=false; lastSave=millis(); lastRtcTick=millis(); exitSince=0;
  renderedColorLines=0;seenColorPalettes=0;
  tft.fillScreen(BG);
  
  mode=GAME; benchmarkStart=millis(); nextFrameUs=micros(); bankMisses=0;bankReadUs=0;emulationUs=0;displayUs=0;displayedFrames=0;displayedPixels=0;lastCapturedFrame=0;lastDisplayMs=millis();__atomic_fetch_add(&displayGeneration,1u,__ATOMIC_RELEASE);__atomic_store_n(&displayRunning,true,__ATOMIC_RELEASE);
  Serial.printf("COLOR mode=%s gb_state=%u free_heap=%u\n",gb.cgb.cgbMode ? "GBC" : "GB",(unsigned)sizeof(gb_s),(unsigned)rp2040.getFreeHeap());
  Serial.printf("ROM OK: %s (%u bytes), save %u, lectura %s\n",romPaths[selected].c_str(),(unsigned)size,(unsigned)saveBytes,streamedRom ? "SD con cache" : "RAM");
}
static void startColorDemo() {
  stopDisplay();
  if(mode==GAME) saveGame();
  romFile.close();rom=nullptr;romBytes=sizeof(colorDemo);streamedRom=false;
  rom=reinterpret_cast<uint8_t*>(sharedStorage);
  memcpy(rom,colorDemo,romBytes);memset(cartRam,0xff,sizeof(cartRam));
  emulationError=false;saveBytes=0;ramDirty=false;savePath="";
  gb_init_error_e result=gb_init(&gb,romRead,ramRead,ramWrite,gbError,nullptr);
  if(result!=GB_INIT_NO_ERROR) {mode=ERROR_SCREEN;message("ERROR DEMO","El nucleo no pudo iniciar la prueba.");return;}
  gb_init_lcd(&gb,drawLine);gb.direct.frame_skip=false;
  videoFrame=0;renderedColorLines=0;seenColorPalettes=0;
  lastSave=millis();lastRtcTick=millis();exitSince=0;
  tft.fillScreen(BG);mode=GAME;benchmarkStart=millis();nextFrameUs=micros();bankMisses=0;bankReadUs=0;emulationUs=0;displayUs=0;displayedFrames=0;displayedPixels=0;lastCapturedFrame=0;lastDisplayMs=millis();__atomic_fetch_add(&displayGeneration,1u,__ATOMIC_RELEASE);__atomic_store_n(&displayRunning,true,__ATOMIC_RELEASE);
  Serial.printf("COLOR_DEMO_STARTED mode=%u gb_state=%u free_heap=%u\n",(unsigned)gb.cgb.cgbMode,(unsigned)sizeof(gb_s),(unsigned)rp2040.getFreeHeap());
}
struct TestShape {int x,y,w,h; bool circle;};
static const TestShape testShapes[NKEYS] = {
  {50,83,40,30,false}, {50,145,40,30,false},
  {7,114,40,30,false}, {93,114,40,30,false},
  {260,114,30,30,true}, {230,150,30,30,true},
  {230,78,30,30,true}, {200,114,30,30,true},
  {8,40,45,24,false}, {267,40,45,24,false},
  {145,183,48,20,false}, {85,183,48,20,false},
  {15,207,43,17,false}, {65,207,43,17,false}
};
static int lastTestState[NKEYS];
static uint32_t lastTemperature=0, testExitSince=0;
static void testStatus(const char *action, const char *name) {
  tft.fillRect(60,230,260,10,BG);
  tft.setTextSize(1); tft.setTextColor(ILI9341_CYAN); tft.setCursor(60,230);
  tft.printf("%s %s",action,name);
}
static void testTemperature() {
  float temperature=analogReadTemp();
  tft.fillRect(237,5,83,22,BG);
  tft.setTextSize(1); tft.setTextColor(ILI9341_YELLOW); tft.setCursor(239,12);
  tft.printf("T:%.1f C",temperature);
  Serial.printf("Temperatura interna RP2350: %.1f C\n",temperature);
  lastTemperature=millis();
}
static void buttonsDraw() {
  for(int i=0;i<NKEYS;++i) {
    const auto &s=testShapes[i];
    bool pressed=keys[i].down && !keys[i].disabled && !keys[i].blocked;
    int state=keys[i].disabled ? 2 : (int)pressed;
    if(lastTestState[i]==state) continue;
    bool initial=lastTestState[i]<0;
    lastTestState[i]=state;
    uint16_t color=pressed ? ILI9341_GREEN : 0x8410;
    uint16_t outline=keys[i].disabled ? 0xFD20 : ILI9341_WHITE;
    if(s.circle) {
      tft.fillCircle(s.x+15,s.y+15,14,color);
      tft.drawCircle(s.x+15,s.y+15,14,outline);
      text(s.x+9,s.y+8,keys[i].name,outline,2);
    } else {
      tft.fillRoundRect(s.x,s.y,s.w,s.h,5,color);
      tft.drawRoundRect(s.x,s.y,s.w,s.h,5,outline);
      int labelWidth=strlen(keys[i].name)*6;
      text(s.x+(s.w-labelWidth)/2,s.y+(s.h-8)/2,keys[i].name,outline);
    }
    if(!initial) testStatus(keys[i].disabled ? "BLOQUEADO:" : (pressed ? "PULSADO:" : "SOLTADO:"),keys[i].name);
  }
  if(millis()-lastTemperature>=2000) testTemperature();
}
static void enterTest() {
  mode=TEST; tft.fillScreen(BG); text(62,7,"TEST CONSOLA",ILI9341_CYAN,2);
  tft.drawFastHLine(0,31,320,ILI9341_WHITE);
  text(48,67,"DIRECCIONES",ILI9341_YELLOW);
  text(228,67,"ACCION",ILI9341_YELLOW);
  text(143,94,"FILTROS",ILI9341_CYAN);
  text(143,106,"15 / 120ms",ILI9341_CYAN);
  text(143,122,"U/R: UNO",ILI9341_YELLOW);
  text(143,149,"BLOQ:",0xFD20);
  text(143,161,"A/Y",0xFD20);
  tft.drawFastHLine(0,179,320,ILI9341_WHITE);
  text(65,44,"SELECT 1s: INICIO",ILI9341_YELLOW);
  text(65,56,"X = A EN LOS JUEGOS",ILI9341_CYAN);

  tft.drawFastHLine(0,227,320,ILI9341_WHITE);
  text(8,230,"ULTIMO:",ILI9341_YELLOW);
  for(int &state:lastTestState) state=-1;
  testExitSince=0;lastTest=0;
  testStatus("LISTO","");
  buttonsDraw();
  testTemperature();
  Serial.println("UI ESTADO BOTONES");
}
void setup() {
  Serial.begin(115200);
  pinMode(17,OUTPUT); digitalWrite(17,LOW); // Audio pendiente: apagado.
  pinMode(13,OUTPUT); digitalWrite(13,HIGH);
  pinMode(SD_CS,OUTPUT); digitalWrite(SD_CS,HIGH);
  for (auto &k:keys) pinMode(k.pin,INPUT_PULLUP);
  delay(100);
  for (auto &k:keys) {
    k.raw=digitalRead(k.pin)==LOW; k.down=false; k.event=false;
    k.blocked=k.raw; k.changed=millis();
    k.disabled=faultyButton(&k-keys);
    previousSamples[&k-keys]=k.raw; inputLevels[&k-keys]=k.raw;
    sampleCounts[&k-keys]=1;
    if (k.blocked) Serial.printf("Ignorado hasta soltar: %s GP%u\n",k.name,k.pin);
  }
  if(!add_repeating_timer_us(-1000,sampleButtons,nullptr,&buttonTimer)) {
    Serial.println("ERROR: no se pudo iniciar muestreo de botones");
  }
  SPI1.setSCK(10); SPI1.setTX(11); SPI1.setRX(12); SPI1.begin();
  tft.begin(8000000); tft.setRotation(3); tft.setTextWrap(false);
  delay(30);tft.setSPISpeed(24000000);
  homeDraw();
  Serial.println("ConsolaColor experimental lista. GB/GBC, no GBA.");
}
static int audioAmplitude=9000;
static int audioBits=16;
static bool audioSwappedClocks=false;
static void adjustAudio(int delta) {
  audioAmplitude=constrain(audioAmplitude+delta,0,12000);
  char label[24];snprintf(label,sizeof(label),"NIVEL %d%%",audioAmplitude*100/12000);
  testStatus("AUDIO:",label);Serial.printf("AUDIO_LEVEL amplitude=%d max=12000\n",audioAmplitude);
}
static void probeAudioPins() {
  uint32_t transitions[3]={},highs[3]={};const int pins[]={18,19,20};
  uint32_t previous=gpio_get_all();
  for(int n=0;n<20000;++n) {
    uint32_t levels=gpio_get_all();
    for(int j=0;j<3;++j) {transitions[j]+=!!((levels^previous)&(1u<<pins[j]));highs[j]+=!!(levels&(1u<<pins[j]));}
    previous=levels;
  }
  Serial.printf("AUDIO_PINS DIN18_edges=%lu GP19_edges=%lu GP20_edges=%lu highs=%lu,%lu,%lu samples=20000 (activity_only)\n",(unsigned long)transitions[0],(unsigned long)transitions[1],(unsigned long)transitions[2],(unsigned long)highs[0],(unsigned long)highs[1],(unsigned long)highs[2]);
}
static void testAudio() {
  I2S consoleAudio(OUTPUT);
  digitalWrite(17,LOW);
  consoleAudio.setBCLK(19);consoleAudio.setDATA(18);
  consoleAudio.setBitsPerSample(audioBits);consoleAudio.setBuffers(4,128);
  if(audioSwappedClocks) consoleAudio.swapClocks();
  if(!consoleAudio.begin(48000)) {
    testStatus("AUDIO:","ERROR I2S");Serial.println("AUDIO_ERROR begin failed");return;
  }
  testStatus("AUDIO:","ENVIO I2S");
  for(int n=0;n<2400;++n) {if(audioBits==32) consoleAudio.write32(0,0);else consoleAudio.write16(0,0);}
  digitalWrite(17,HIGH);
  Serial.printf("AUDIO_BEGIN rate=48000 bits=%d swapped_clocks=%u din=18 sd=17 sd_level=%u amplitude=%d channels=identical\n",audioBits,(unsigned)audioSwappedClocks,(unsigned)digitalRead(17),audioAmplitude);
  uint32_t frames=0;
  for(int hz : {440,880}) {
    const int count=48000*2;
    for(int n=0;n<count;++n) {
      float envelope=1.0f;
      if(n<480) envelope=n/480.0f;
      else if(n>=count-480) envelope=(count-1-n)/480.0f;
      int16_t sample=(int16_t)(audioAmplitude*envelope*sinf(6.28318530718f*hz*n/48000.0f));
      if(audioBits==32) consoleAudio.write32((int32_t)sample*65536,(int32_t)sample*65536);else consoleAudio.write16(sample,sample);
      ++frames;if(n==2048) probeAudioPins();
    }
    for(int n=0;n<9600;++n) {if(audioBits==32) consoleAudio.write32(0,0);else consoleAudio.write16(0,0);}
  }
  consoleAudio.flush();delay(30);digitalWrite(17,LOW);consoleAudio.end();
  testStatus("AUDIO:","ENVIO TERMINADO");
  Serial.printf("AUDIO_END tone_frames=%lu duration_ms=4000 speaker_feedback=unknown\n",(unsigned long)frames);
}
// Passive comparison only: GP6/GP7 remain inputs throughout.
static void sendFrameBytes(const uint8_t *data,size_t length) {
  size_t sent=0;uint32_t lastProgress=millis();
  while(sent<length && millis()-lastProgress<8000) {
    size_t count=Serial.write(data+sent,min((size_t)256,length-sent));
    if(count) {sent+=count;lastProgress=millis();}
    else delay(1);
    yield();
  }
  Serial.println("END_FRAME");
}
static void probeDirectionPulls() {
  cancel_repeating_timer(&buttonTimer);
  const char *names[]={"BOTH_PULLUP","UP_PULLUP_RIGHT_FLOAT","UP_FLOAT_RIGHT_PULLUP","BOTH_PULLUP_NO_HYST"};
  Serial.println("BEGIN_PULL_PROBE 0=none 1=UP 2=RIGHT 3=both");
  for(int profile=0;profile<4;++profile) {
    gpio_set_pulls(6,profile!=2,false);
    gpio_set_pulls(7,profile!=1,false);
    gpio_set_input_hysteresis_enabled(6,profile!=3);
    gpio_set_input_hysteresis_enabled(7,profile!=3);
    delayMicroseconds(2000);
    uint32_t counts[4]={};
    for(int n=0;n<2048;++n) {
      uint32_t levels=gpio_get_all();
      unsigned mask=((levels&(1u<<6)) ? 0 : 1)|((levels&(1u<<7)) ? 0 : 2);
      ++counts[mask];delayMicroseconds(5);
    }
    Serial.printf("PULL %s NONE=%lu UP=%lu RIGHT=%lu BOTH=%lu\n",names[profile],(unsigned long)counts[0],(unsigned long)counts[1],(unsigned long)counts[2],(unsigned long)counts[3]);
  }
  gpio_pull_up(6);gpio_pull_up(7);
  gpio_set_input_hysteresis_enabled(6,true);gpio_set_input_hysteresis_enabled(7,true);
  if(!add_repeating_timer_us(-1000,sampleButtons,nullptr,&buttonTimer)) Serial.println("ERROR INPUT TIMER");
  Serial.println("END_PULL_PROBE restored=pullup,hysteresis");
}
void loop() {
  readButtons();
  if (Serial.available()) {
    char c=Serial.read();
    if (c=='t' && mode!=GAME) enterTest();
    if(c=='k' && mode==TEST) probeDirectionPulls();
    if(c=='a' && mode==TEST) testAudio();
    if(c=='+' && mode==TEST) adjustAudio(1000);
    if(c=='-' && mode==TEST) adjustAudio(-1000);
    if(c=='j' && mode==TEST) {audioBits=audioBits==16 ? 32 : 16;Serial.printf("AUDIO_BITS=%d\n",audioBits);}
    if(c=='w' && mode==TEST) {audioSwappedClocks=!audioSwappedClocks;Serial.printf("AUDIO_SWAPPED_CLOCKS=%u\n",(unsigned)audioSwappedClocks);}
    if ((c=='r' || c=='m') && mode!=GAME) mountCard();
    if(c=='h') {
      stopDisplay();
      if(mode==GAME) {saveGame();romFile.close();rom=nullptr;romBytes=0;}
      homeDraw();
    }
    if(c=='d') startColorDemo();
    if(c>='0' && c<='9' && mode!=GAME && c-'0'<romCount) {selected=c-'0';loadGame();}
    if(c=='p') Serial.printf("PERF frames=%lu ms=%lu fps=%.2f sd_misses=%lu sd_ms=%lu cpu_ms=%lu heap=%u pad=%02x\n",(unsigned long)videoFrame,(unsigned long)(millis()-benchmarkStart),videoFrame*1000.0/(millis()-benchmarkStart+1),(unsigned long)bankMisses,(unsigned long)(bankReadUs/1000),(unsigned long)(emulationUs/1000),(unsigned)rp2040.getFreeHeap(),(unsigned)gb.direct.joypad);
    if(c=='b') {fastRendering=!fastRendering;Serial.printf("FAST_RENDER=%u\n",fastRendering);}
    if(c=='n') {displayEnabled=!displayEnabled;Serial.printf("DISPLAY=%u\n",displayEnabled);}
    if(c=='q') Serial.printf("DETAIL display_ms=%lu shown=%lu age_ms=%lu state=%lu pc=%04x bank=%u lcd=%02x\n",(unsigned long)(displayUs/1000),(unsigned long)displayedFrames,(unsigned long)(millis()-lastDisplayMs),(unsigned long)__atomic_load_n(&frameState,__ATOMIC_ACQUIRE),(unsigned)gb.cpu_reg.pc.reg,(unsigned)gb.selected_rom_bank,(unsigned)gb.hram_io[0x40]);
    if(mode==GAME && (c=='A' || c=='S' || c=='B' || c=='R')) {
      diagnosticPad=(uint8_t)~(c=='A' ? JOYPAD_A : c=='S' ? JOYPAD_START : c=='B' ? JOYPAD_B : JOYPAD_RIGHT);
      diagnosticPadUntil=millis()+(c=='R' ? 1000 : 180);
    }
    if(c=='Z' && mode!=GAME) {
      tft.begin(8000000);tft.setRotation(3);tft.setTextWrap(false);
      tft.fillScreen(ILI9341_RED);delay(300);tft.fillScreen(ILI9341_GREEN);delay(300);tft.fillScreen(ILI9341_BLUE);delay(300);
      tft.setSPISpeed(24000000);homeDraw();Serial.println("PANEL_RESET init=8MHz run=24MHz");
    }
    if(c=='u' && mode==HOME) {
      homeDraw();Serial.println("FRAME_RGB565_320_240");
      sendFrameBytes(reinterpret_cast<const uint8_t*>(sharedStorage),320*240*2);
    }
    if(c=='u' && mode==GAME) {
      Serial.println("FRAME_RGB565_160_144");
      sendFrameBytes(reinterpret_cast<const uint8_t*>(colorFrame),sizeof(colorFrame));
    }
    if(c=='o' && mode!=GAME && romCount) {
      FSInfo info;
      if(SDFS.info(info)) Serial.printf("SD_SPACE total=%llu used=%llu free=%llu\n",(unsigned long long)info.totalBytes,(unsigned long long)info.usedBytes,(unsigned long long)(info.totalBytes-info.usedBytes));
    }
    if(c=='g' && mode!=GAME && romCount) {
      File verify=SD.open(romPaths[selected],FILE_READ);
      if(verify) {
        uint32_t pos=0,start=millis();uint16_t sum=0,expected=0;int count;
        uint8_t *chunk=reinterpret_cast<uint8_t*>(sharedStorage);
        while((count=verify.read(chunk,BANK_BYTES))>0) {
          for(int j=0;j<count;++j,++pos) {
            if(pos==0x14e) expected=chunk[j]<<8;
            else if(pos==0x14f) expected|=chunk[j];
            else sum+=chunk[j];
          }
        }
        verify.close();
        Serial.printf("ROM_VERIFY path=%s bytes=%lu ms=%lu checksum=%04x expected=%04x match=%u\n",romPaths[selected].c_str(),(unsigned long)pos,(unsigned long)(millis()-start),sum,expected,(unsigned)(sum==expected));
      }
    }
    if(c=='Q') Serial.printf("VIDEO shown=%lu changed_tiles=%u pixels_sent=%lu\n",(unsigned long)displayedFrames,(unsigned)changedTiles,(unsigned long)displayedPixels);
    if(c=='l') for(int j=0;j<romCount;++j) Serial.printf("ROM %d %s\n",j,romPaths[j].c_str());
    if(c=='c') Serial.printf("COLOR_STATUS mode=%u lines=%lu palettes=%04x red=%04x green=%04x blue=%04x heap=%u\n",(unsigned)gb.cgb.cgbMode,(unsigned long)renderedColorLines,(unsigned)seenColorPalettes,(unsigned)rgb555to565(gb.cgb.fixPalette[1]),(unsigned)rgb555to565(gb.cgb.fixPalette[5]),(unsigned)rgb555to565(gb.cgb.fixPalette[9]),(unsigned)rp2040.getFreeHeap());
    if (c=='v' && mode!=GAME) {enterTest();beginDirectionTrace();}
    if (c=='z') endDirectionTrace();
    if(c=='>' && mode==HOME) homeSlide(1);
    if(c=='<' && mode==HOME) homeSlide(-1);
    if (c=='s') Serial.printf("UI estado=%d (0 inicio,1 sin SD,2 biblioteca,3 botones,4 juego,5 error,6 controles) opcion=%d juegos=%d\n",(int)mode,homeSelected,romCount);
    if(c=='i') {
      const uint32_t levels=gpio_get_all();
      Serial.printf("INPUT_SAMPLER ticks=%lu age_us=%lu\n",(unsigned long)inputSampleTicks,(unsigned long)(micros()-lastInputSampleUs));
      for(int j=0;j<NKEYS;++j) {const auto &k=keys[j];
        Serial.printf("INPUT %s GP%u physical=%u filtered=%u disabled=%u wait_release=%u active=%u stable_ms=%u\n",k.name,k.pin,(unsigned)!(levels&(1u<<k.pin)),k.raw,k.disabled,k.blocked,k.down,(unsigned)sampleCounts[j]);
      }
    }
    if(c=='e') Serial.printf("DIRECTIONS original_buttons=enabled exclusive=1 hold=while_pressed tie=RIGHT mapped=%u\n",(unsigned)priorityDirectionMask);
  }
  if (mode==HOME) {
    if(keys[SELECT].event) {startColorDemo();return;}
    if(keys[RIGHT].event && !keys[LEFT].down) homeSlide(1);
    else if(keys[LEFT].event && !keys[RIGHT].down) homeSlide(-1);
    if(keys[START].event || keys[X].event || keys[A].event) {
      if(homeSelected==0) enterTest(); else mountCard();
    }
    delay(1); return;
  }
  if (mode==NO_CARD) {
    if (keys[SELECT].event || keys[B].event) homeDraw();
    else if (keys[START].event || keys[X].event || keys[A].event) mountCard();
    delay(1); return;
  }
  if(mode==TEST) {
    // Every physical key is observed continuously; no blocking audio or
    // hidden combination can permanently disable keys from this screen.
    if(millis()-lastTest>=30) {buttonsDraw();lastTest=millis();}
    if(keys[SELECT].down && !keys[START].down) {
      if(!testExitSince) testExitSince=millis();
      if(millis()-testExitSince>=1000) {homeDraw();return;}
    } else testExitSince=0;
    delay(1);return;
  }
  if (mode==MENU) {
    if (keys[SELECT].event || keys[B].event) {homeDraw();return;}
    if (keys[UP].event) {selected=(selected+romCount-1)%romCount;menuDraw();}
    if (keys[DOWN].event) {selected=(selected+1)%romCount;menuDraw();}
    if (keys[START].event || keys[X].event || keys[A].event) controlsDraw();
    delay(1);return;
  }
  if(mode==CONTROLS) {
    if(keys[B].event) {mode=MENU;menuDraw();}
    else if(keys[SELECT].event) enterTest();
    else if(keys[START].event || keys[X].event || keys[A].event) loadGame();
    delay(1);return;
  }
  if (mode==ERROR_SCREEN) {
    if (keys[START].event) {if(romCount) {mode=MENU;menuDraw();} else homeDraw();}
    delay(1);return;
  }
  uint8_t pad=0xff;
  if(keys[X].down) pad&=~JOYPAD_A;
  if(keys[B].down) pad&=~JOYPAD_B;
  if(keys[SELECT].down) pad&=~JOYPAD_SELECT;
  if(keys[START].down) pad&=~JOYPAD_START;
  if(keys[RIGHT].down) pad&=~JOYPAD_RIGHT;
  if(keys[LEFT].down) pad&=~JOYPAD_LEFT;
  if(keys[UP].down) pad&=~JOYPAD_UP;
  if(keys[DOWN].down) pad&=~JOYPAD_DOWN;
  if((int32_t)(diagnosticPadUntil-millis())>0) pad&=diagnosticPad;
  gb.direct.joypad=pad;
  uint32_t frameStart=micros();
  if(millis()-lastRtcTick>=1000) {gb_tick_rtc(&gb);lastRtcTick+=1000;}
  // Skip pixel generation as well as SPI upload on undisplayed frames.
  // Render as soon as the display buffer is available, rather than
  // waiting for a fixed one-in-four frame phase. Busy frames skip PPU work.
  const uint32_t screenState=__atomic_load_n(&frameState,__ATOMIC_ACQUIRE);
  bool capture=displayEnabled && (!fastRendering || (screenState<=1 && (videoFrame==0 || videoFrame-lastCapturedFrame>=2)));
  gb.display.lcd_draw_line=capture ? drawLine : nullptr;
  if(capture) lastCapturedFrame=videoFrame;
  gb_run_frame(&gb);
  emulationUs+=(uint32_t)(micros()-frameStart);
  ++videoFrame;
  if (emulationError) {stopDisplay();mode=ERROR_SCREEN;message("ERROR EMULACION","START: volver al menu");return;}
  if(keys[START].down && keys[SELECT].down) {
    if (!exitSince) exitSince=millis();
    if (millis()-exitSince>=1000) {stopDisplay();saveGame();romFile.close();rom=nullptr;if(romCount) {mode=MENU;menuDraw();} else homeDraw();return;}
  } else exitSince=0;
  if (millis()-lastSave>=30000) {saveGame();lastSave=millis();}
  // Account for a slow displayed frame across the following skipped frames.
  // Limiting every frame individually made display time an extra slowdown.
  nextFrameUs+=16743;
  int32_t waitUs=(int32_t)(nextFrameUs-micros());
  if(waitUs>0) delayMicroseconds((uint32_t)waitUs);
  else if(waitUs < -250000) nextFrameUs=micros();
}
