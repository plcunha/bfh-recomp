// 00848716 FUN_00848716 [[00848716, 008487d2]]

undefined4 __thiscall FUN_00848716(int param_1,int *param_2)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  
  if (param_2 == (int *)0x0) {
    uVar4 = 5;
  }
  else {
    (**(code **)(*param_2 + 0x18))(param_1 + 0xa8);
    while (**(int **)(param_1 + 0x40) != 0) {
      piVar3 = (int *)func_0x0084f36a();
      if (piVar3 != (int *)0x0) {
        if (0x1e < ((char)piVar3[2] - (char)*(undefined4 *)(param_1 + 0x50) & 0x3fU)) {
          *(int *)(param_1 + 0x78) = *(int *)(param_1 + 0x78) + 1;
          return 0xf;
        }
        FUN_0081408c(piVar3[5],0x5c1);
        FUN_0084924a(0xf);
        FUN_00849290(*(undefined4 *)(param_1 + 0x4c),*(undefined4 *)(param_1 + 0xe8));
        cVar2 = (**(code **)(*param_2 + 8))(piVar3[5],*piVar3);
        if (cVar2 == '\0') {
          return 6;
        }
        iVar1 = piVar3[2];
        *(int *)(param_1 + 0x58) = *(int *)(param_1 + 0x58) + 1;
        *(int *)(param_1 + 0x54) = iVar1;
        *(int *)(param_1 + 0x68) = *(int *)(param_1 + 0x68) + *piVar3;
        func_0x0084f346();
      }
    }
    FUN_008484c2();
    uVar4 = 0;
  }
  return uVar4;
}


