// 006b0630 FUN_006b0630 [[006b0630, 006b0637]]

int FUN_006b0630(void)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)FUN_0050e7ad();
  if (piVar1 == (int *)0x0) {
    iVar2 = -1;
  }
  else {
    iVar2 = (**(code **)(*piVar1 + 0x40))();
    if (iVar2 == -1) {
      iVar2 = (**(code **)(*piVar1 + 0x38))();
      if (iVar2 != 8) {
        iVar2 = (**(code **)(*piVar1 + 0x38))();
        if (iVar2 == 0x21) {
          iVar2 = 0;
        }
        else {
          iVar2 = (**(code **)(*piVar1 + 0x38))();
          iVar2 = (-(uint)(iVar2 != 0x31) & 0xfffffffd) + 1;
        }
        return iVar2 + 1;
      }
    }
    else {
      iVar2 = (**(code **)(*piVar1 + 0x40))();
      if (0 < iVar2) {
        if (iVar2 < 3) {
          return iVar2;
        }
        return 2;
      }
    }
    iVar2 = 0;
  }
  return iVar2;
}


