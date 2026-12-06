// Pre-script: adds the RAM code, RAM and peripheral blocks, Thumb mode, vector-table entry points.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import java.io.File;
import java.math.BigInteger;
import java.nio.file.Files;

public class OrbaSetup extends GhidraScript {
    @Override
    public void run() throws Exception {
        Memory mem = currentProgram.getMemory();
        String dir = getScriptArgs()[0];
        byte[] ram = Files.readAllBytes(new File(dir, "ram.bin").toPath());
        Address ramCode = toAddr(0x20010000L);
        MemoryBlock rc = mem.createInitializedBlock("ram_code", ramCode, new java.io.ByteArrayInputStream(ram), ram.length, monitor, false);
        rc.setPermissions(true, false, true);
        mem.getBlock(toAddr(0x08000000L)).setPermissions(true, false, true);
        mem.createUninitializedBlock("dtcm", toAddr(0x20000000L), 0x10000, false).setPermissions(true, true, false);
        long ramEnd = 0x20010000L + ram.length;
        mem.createUninitializedBlock("sram", toAddr(ramEnd), 0x20040000L - ramEnd, false).setPermissions(true, true, false);
        MemoryBlock p = mem.createUninitializedBlock("periph", toAddr(0x40000000L), 0x20000000L, false);
        p.setPermissions(true, true, false);
        p.setVolatile(true);
        MemoryBlock scs = mem.createUninitializedBlock("scs", toAddr(0xE0000000L), 0x100000, false);
        scs.setVolatile(true);
        String[][] periph = {
            {"40000000", "TIM2"}, {"40000400", "TIM3"}, {"40000800", "TIM4"}, {"40000C00", "TIM5"}, {"40001000", "TIM6"},
            {"40001400", "TIM7"}, {"40001800", "TIM12"}, {"40001C00", "TIM13"}, {"40002000", "TIM14"}, {"40002800", "RTC"},
            {"40002C00", "WWDG"}, {"40003000", "IWDG"}, {"40003800", "SPI2"}, {"40003C00", "SPI3"}, {"40004400", "USART2"},
            {"40004800", "USART3"}, {"40004C00", "UART4"}, {"40005000", "UART5"}, {"40005400", "I2C1"}, {"40005800", "I2C2"},
            {"40005C00", "I2C3"}, {"40007000", "PWR"}, {"40007400", "DAC"}, {"40010000", "TIM1"}, {"40010400", "TIM8"},
            {"40011000", "USART1"}, {"40011400", "USART6"}, {"40012000", "ADC1"}, {"40012100", "ADC2"}, {"40012200", "ADC3"},
            {"40012300", "ADC_COMMON"}, {"40013000", "SPI1"}, {"40013400", "SPI4"}, {"40013800", "SYSCFG"}, {"40013C00", "EXTI"},
            {"40014000", "TIM9"}, {"40014400", "TIM10"}, {"40014800", "TIM11"}, {"40015000", "SPI5"}, {"40015800", "SAI1"},
            {"40015804", "SAI1_Block_A"}, {"40015824", "SAI1_Block_B"}, {"40015C00", "SAI2"}, {"40015C04", "SAI2_Block_A"},
            {"40015C24", "SAI2_Block_B"}, {"40020000", "GPIOA"}, {"40020400", "GPIOB"}, {"40020800", "GPIOC"},
            {"40020C00", "GPIOD"}, {"40021C00", "GPIOH"}, {"40023000", "CRC"}, {"40023800", "RCC"}, {"40023C00", "FLASH_R"},
            {"40026000", "DMA1"}, {"40026400", "DMA2"}, {"50000000", "USB_OTG_FS"}, {"40040000", "USB_OTG_HS"},
            {"E0042000", "DBGMCU"}, {"E000ED00", "SCB"}, {"E000E100", "NVIC"}, {"E000E010", "SysTick"}};
        for (String[] pe : periph) {
            createLabel(toAddr(Long.parseLong(pe[0], 16)), pe[1], true, SourceType.USER_DEFINED);
        }
        Register tmode = currentProgram.getProgramContext().getRegister("TMode");
        for (MemoryBlock b : new MemoryBlock[] {mem.getBlock(toAddr(0x08000000L)), rc}) {
            currentProgram.getProgramContext().setValue(tmode, b.getStart(), b.getEnd(), BigInteger.ONE);
        }
        String[][] known = {{"080019e4", "HAL_GPIO_Init"}, {"08001ba0", "HAL_GPIO_DeInit"}, {"08001cc8", "HAL_GPIO_WritePin"}};
        for (String[] k : known) {
            Address a = toAddr(Long.parseLong(k[0], 16));
            disassemble(a);
            createFunction(a, k[1]);
            createLabel(a, k[1], true, SourceType.USER_DEFINED);
        }
        String[] names = {"Reset", "NMI", "HardFault", "MemManage", "BusFault", "UsageFault"};
        for (int i = 1; i < 128; i++) {
            long v = getInt(toAddr(0x08000000L + 4L * i)) & 0xffffffffL;
            if ((v & 1) == 0 || !(v >= 0x08000000L && v < 0x08010000L || v >= 0x20010000L && v < ramEnd)) continue;
            Address a = toAddr(v & ~1L);
            String n = i <= 6 ? names[i - 1] + "_Handler" : (i >= 16 ? "IRQ" + (i - 16) + "_Handler" : "Vec" + i + "_Handler");
            createLabel(a, n, true, SourceType.USER_DEFINED);
            disassemble(a);
            createFunction(a, n);
        }
        // Long calls (blx rN) hide most call targets from analysis: every odd word that points at a
        // `push {.., lr}` is taken as a function entry.
        for (MemoryBlock b : new MemoryBlock[] {mem.getBlock(toAddr(0x08000000L)), rc}) {
            for (long o = 0; o + 4 <= b.getSize(); o += 2) {
                long v = getInt(b.getStart().add(o)) & 0xffffffffL;
                if ((v & 1) == 0 || !(v >= 0x08000000L && v < 0x08010000L || v >= 0x20010000L && v < ramEnd)) continue;
                Address a = toAddr(v & ~1L);
                int h = getShort(a) & 0xffff;
                boolean push = (h & 0xff00) == 0xb500 || h == 0xe92d;
                if (push && getFunctionAt(a) == null) {
                    disassemble(a);
                    createFunction(a, null);
                }
            }
        }
    }
}
