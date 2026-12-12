// 00848467 FUN_00848467 [[00848467, 008484c1]]

int FUN_00848467(int *param_1,uint *param_2)

{
  int *piVar1;
  int iStack_c;
  
  piVar1 = (int *)FUN_0084f1b2();
  if (piVar1 == (int *)0x0) {
    iStack_c = 8;
  }
  else {
    iStack_c = piVar1[3];
    if ((iStack_c == 0) && (*piVar1 != 0)) {
      if (*(ushort *)(piVar1[5] + piVar1[1]) == 0) {
        return 9;
      }
      *param_2 = (uint)*(ushort *)(piVar1[5] + piVar1[1]);
      *param_1 = piVar1[5] + 2 + piVar1[1];
    }
    FUN_0084f17f();
  }
  return iStack_c;
}


