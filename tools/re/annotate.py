"""Replace Ghidra's DAT_<addr> literal-pool reads in build/re/decomp.c with their values and names."""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from image import ROOT, Image  # noqa: E402

PERIPH = {
    0x40000000: "TIM2", 0x40000400: "TIM3", 0x40000800: "TIM4", 0x40000C00: "TIM5", 0x40001000: "TIM6",
    0x40001400: "TIM7", 0x40001800: "TIM12", 0x40001C00: "TIM13", 0x40002000: "TIM14", 0x40002800: "RTC",
    0x40002C00: "WWDG", 0x40003000: "IWDG", 0x40003800: "SPI2", 0x40003C00: "SPI3", 0x40004400: "USART2",
    0x40004800: "USART3", 0x40004C00: "UART4", 0x40005000: "UART5", 0x40005400: "I2C1", 0x40005800: "I2C2",
    0x40005C00: "I2C3", 0x40007000: "PWR", 0x40007400: "DAC", 0x40007800: "UART7", 0x40007C00: "UART8",
    0x40010000: "TIM1", 0x40010400: "TIM8", 0x40011000: "USART1", 0x40011400: "USART6", 0x40012000: "ADC1",
    0x40012100: "ADC2", 0x40012200: "ADC3", 0x40012300: "ADC_COMMON", 0x40013000: "SPI1", 0x40013400: "SPI4",
    0x40013800: "SYSCFG", 0x40013C00: "EXTI", 0x40014000: "TIM9", 0x40014400: "TIM10", 0x40014800: "TIM11",
    0x40015000: "SPI5", 0x40015800: "SAI1", 0x40015804: "SAI1_A", 0x40015824: "SAI1_B", 0x40015C00: "SAI2",
    0x40015C04: "SAI2_A", 0x40015C24: "SAI2_B", 0x40020000: "GPIOA", 0x40020400: "GPIOB", 0x40020800: "GPIOC",
    0x40020C00: "GPIOD", 0x40021C00: "GPIOH", 0x40023000: "CRC", 0x40023800: "RCC", 0x40023C00: "FLASH",
    0x40026000: "DMA1", 0x40026400: "DMA2", 0x50000000: "USB_OTG_FS", 0x40040000: "USB_OTG_HS",
    0xE0042000: "DBGMCU", 0xE000ED00: "SCB", 0xE000E100: "NVIC", 0xE000E010: "SysTick",
}
for i in range(8):
    PERIPH[0x40026010 + 0x18 * i] = f"DMA1_Stream{i}"
    PERIPH[0x40026410 + 0x18 * i] = f"DMA2_Stream{i}"


def name(im, v):
    if v in PERIPH:
        return PERIPH[v]
    for b, n in PERIPH.items():
        if b <= v < b + 0x400 and n.startswith(("GPIO", "RCC", "SPI", "I2C", "TIM", "SAI", "ADC", "PWR", "USART")):
            return f"{n}+{v - b:#x}"
    if im.seg(v)[0] is not None:
        s = im.cstr(v)
        if s and len(s) > 2:
            return '"' + s[:60].replace("\n", "\\n").replace("*/", "*_/") + '"'
        if v & 1 and im.seg(v & ~1)[0] is not None:
            return f"FUN_{v & ~1:08x}"
    return None


def main():
    im = Image()
    src = (ROOT / "build/re/decomp.c").read_text()

    def sub(m):
        a = int(m.group(1), 16)
        v = im.u32(a)
        if v is None:
            return m.group(0)
        n = name(im, v)
        return f"{v:#x}/*{n}*/" if n else f"{v:#x}"

    (ROOT / "build/re/decomp_a.c").write_text(re.sub(r"\bDAT_([0-9a-f]{8})\b", sub, src))


if __name__ == "__main__":
    main()
