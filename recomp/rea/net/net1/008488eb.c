// 008488eb FUN_008488eb [[008488eb, 0084896b]]

uint FUN_008488eb(undefined4 param_1,uint *param_2)

{
  uint uVar1;
  uint *puVar2;
  ushort uVar3;
  uint uVar4;
  
  puVar2 = (uint *)FUN_0084f1b2();
  if (puVar2 == (uint *)0x0) {
    uVar4 = 8;
  }
  else {
    uVar4 = puVar2[3];
    if ((uVar4 == 0) && (uVar1 = *puVar2, uVar1 != 0)) {
      uVar3 = *(ushort *)(puVar2[1] + puVar2[5]);
      if (uVar1 < (uint)uVar3 + puVar2[1]) {
        uVar3 = (short)uVar1 - (short)puVar2[1];
      }
      if (uVar3 == 0) {
        return 9;
      }
      *param_2 = (uint)uVar3;
      memcpy(param_1,puVar2[5] + 2 + puVar2[1],(uint)uVar3);
    }
    FUN_0084f17f();
  }
  return uVar4;
}


