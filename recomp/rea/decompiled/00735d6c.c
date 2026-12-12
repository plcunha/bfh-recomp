// 00735d6c FUN_00735d6c [[00735d6c, 00735d73]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __thiscall FUN_00735d6c(uint param_1,int param_2)

{
  uint uVar1;
  bool bVar2;
  
  uVar1 = param_1 - 0x40;
  if (param_2 != _DAT_00e78f80) {
    if (param_2 == _DAT_00e655b4) {
      bVar2 = uVar1 == 0;
      uVar1 = param_1;
      if (bVar2) {
        uVar1 = 0;
      }
    }
    else {
      uVar1 = ~-(uint)(param_2 != _DAT_00e655b0) & uVar1;
    }
  }
  return uVar1;
}


