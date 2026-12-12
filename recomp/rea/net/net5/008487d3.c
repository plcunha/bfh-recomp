// 008487d3 FUN_008487d3 [[008487d3, 008488ea]]

undefined4 __thiscall FUN_008487d3(int param_1,undefined4 param_2,int param_3)

{
  uint uVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  int iVar5;
  
  iVar2 = param_3;
  if (*(int *)(param_1 + 0xa4) == -1) {
    uVar4 = 9;
  }
  else if (param_3 + 9U < 0x5c1) {
    piVar3 = (int *)FUN_0084f2d2();
    if (piVar3 == (int *)0x0) {
      uVar4 = 0xf;
    }
    else {
      FUN_0081408c(piVar3[5],0x5c1);
      FUN_0081401c(0);
      FUN_0084924a(0xf);
      FUN_00849290(0,0);
      param_3 = iVar2;
      FUN_00813f05(&param_3,0x10);
      iVar5 = *(int *)(param_1 + 0x44);
      if (*(int *)(iVar5 + 0x38) == 1) {
        param_3 = *(int *)(iVar5 + 0x10);
      }
      else {
        param_3 = *(int *)(iVar5 + 0x14);
      }
      iVar5 = ((uint)((*(uint *)(iVar5 + 0x18) & 7) != 0) + (*(uint *)(iVar5 + 0x18) >> 3)) * 8 -
              param_3;
      if (iVar5 != 0) {
        FUN_00813a7e(iVar5);
      }
      uVar1 = *(uint *)(*(int *)(param_1 + 0x44) + 0x18);
      *piVar3 = (uint)((uVar1 & 7) != 0) + (uVar1 >> 3);
      uVar1 = *(uint *)(*(int *)(param_1 + 0x44) + 0x18);
      iVar5 = (uint)((uVar1 & 7) != 0) + (uVar1 >> 3);
      piVar3[1] = iVar5;
      piVar3[2] = *(uint *)(param_1 + 0x48) & 0x3f;
      memcpy(piVar3[5] + iVar5,param_2,iVar2);
      piVar3[1] = piVar3[1] + iVar2;
      *piVar3 = *piVar3 + iVar2;
      *(int *)(param_1 + 0x48) = *(int *)(param_1 + 0x48) + 1;
      uVar4 = 0;
    }
  }
  else {
    uVar4 = 0x10;
  }
  return uVar4;
}


