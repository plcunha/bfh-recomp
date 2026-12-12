// 0065a04d FUN_0065a04d [[0065a04d, 0065a129]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __fastcall FUN_0065a04d(int param_1)

{
  float fVar1;
  float fVar2;
  float *pfVar3;
  int iVar4;
  
  if ((*(uint *)(param_1 + 0x14) & 0x88000) == 0x80000) {
    FUN_0065b2d1();
  }
  *(uint *)(param_1 + 0x14) = *(uint *)(param_1 + 0x14) & 0xfff7ffff;
  if ((-1 < *(int *)(param_1 + 0x14)) && (*(char *)(param_1 + 0x20c) != '\0')) {
    pfVar3 = (float *)(param_1 + 0x198);
    FUN_00658df1();
    fVar2 = (float)_DAT_00dcadf0;
    iVar4 = 3;
    do {
      if ((_DAT_00dcae20 <= pfVar3[0x17]) || (*pfVar3 <= 0.0)) {
        if ((_DAT_00d4a2d0 < pfVar3[0x17]) && (*pfVar3 < 0.0)) {
          fVar1 = *pfVar3 + fVar2;
          goto LAB_0065a0eb;
        }
      }
      else {
        fVar1 = *pfVar3 - fVar2;
LAB_0065a0eb:
        *pfVar3 = fVar1;
      }
      pfVar3 = pfVar3 + 1;
      iVar4 = iVar4 + -1;
    } while (iVar4 != 0);
    iVar4 = *(int *)(param_1 + 0x24);
    FUN_00658dad(param_1 + 0x200);
    FUN_004f8266(*(undefined4 *)(iVar4 + 0x34c));
  }
  *(undefined1 *)(param_1 + 0x20c) = 0;
  return param_1 + 0xe0;
}


