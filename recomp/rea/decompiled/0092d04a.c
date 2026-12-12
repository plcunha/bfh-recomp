// 0092d04a FUN_0092d04a [[0092d04a, 0092d2ac]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __thiscall FUN_0092d04a(int param_1,int param_2,int param_3)

{
  int iVar1;
  int *piVar2;
  int iStack_8;
  
  iStack_8 = param_1;
  if ((((((param_2 == _DAT_00e53a60) &&
         (piVar2 = *(int **)(param_1 + 0x4c), iVar1 = _DAT_00e53a60, piVar2 != (int *)0x0)) ||
        ((param_2 == _DAT_00e53a7c &&
         (piVar2 = *(int **)(param_1 + 0x50), iVar1 = _DAT_00e53a7c, piVar2 != (int *)0x0)))) ||
       ((param_2 == _DAT_00ea1ee4 &&
        (piVar2 = *(int **)(param_1 + 0x40), iVar1 = _DAT_00ea1ee4, piVar2 != (int *)0x0)))) ||
      (((param_2 == _DAT_00e53ad0 &&
        (piVar2 = *(int **)(param_1 + 0x48), iVar1 = _DAT_00e53ad0, piVar2 != (int *)0x0)) ||
       ((((param_2 == _DAT_00e655b0 &&
          (piVar2 = *(int **)(param_1 + 0x54), iVar1 = _DAT_00e655b0, piVar2 != (int *)0x0)) ||
         ((param_2 == _DAT_00d3a8c4 &&
          (piVar2 = *(int **)(param_1 + 0x44), iVar1 = _DAT_00d3a8c4, piVar2 != (int *)0x0)))) ||
        ((param_2 == _DAT_00d3a9a4 &&
         (piVar2 = *(int **)(param_1 + 0x58), iVar1 = _DAT_00d3a9a4, piVar2 != (int *)0x0)))))))) ||
     (((((param_2 == _DAT_00d3aac0 &&
         (piVar2 = *(int **)(param_1 + 0x5c), iVar1 = _DAT_00d3aac0, piVar2 != (int *)0x0)) ||
        ((((param_2 == _DAT_00d3aa60 &&
           (piVar2 = *(int **)(param_1 + 0x60), iVar1 = _DAT_00d3aa60, piVar2 != (int *)0x0)) ||
          ((param_2 == _DAT_00d3aaa0 &&
           (piVar2 = *(int **)(param_1 + 100), iVar1 = _DAT_00d3aaa0, piVar2 != (int *)0x0)))) ||
         ((((param_2 == _DAT_00d3aa70 &&
            (piVar2 = *(int **)(param_1 + 0x68), iVar1 = _DAT_00d3aa70, piVar2 != (int *)0x0)) ||
           ((param_2 == _DAT_00d3aa80 &&
            (piVar2 = *(int **)(param_1 + 0x6c), iVar1 = _DAT_00d3aa80, piVar2 != (int *)0x0)))) ||
          ((((param_2 == _DAT_00d3a8e4 &&
             (piVar2 = *(int **)(param_1 + 0x70), iVar1 = _DAT_00d3a8e4, piVar2 != (int *)0x0)) ||
            ((param_2 == _DAT_00d3a904 &&
             (piVar2 = *(int **)(param_1 + 0x74), iVar1 = _DAT_00d3a904, piVar2 != (int *)0x0)))) ||
           ((param_2 == _DAT_00d3a8f4 &&
            (piVar2 = *(int **)(param_1 + 0x78), iVar1 = _DAT_00d3a8f4, piVar2 != (int *)0x0))))))))
        )) || ((param_2 == _DAT_00d3aaf4 &&
               (piVar2 = *(int **)(param_1 + 0x7c), iVar1 = _DAT_00d3aaf4, piVar2 != (int *)0x0))))
      || ((((param_2 == _DAT_00d3ab04 &&
            (piVar2 = *(int **)(param_1 + 0x80), iVar1 = _DAT_00d3ab04, piVar2 != (int *)0x0)) ||
           ((param_2 == _DAT_00d3aa90 &&
            (piVar2 = *(int **)(param_1 + 0x84), iVar1 = _DAT_00d3aa90, piVar2 != (int *)0x0)))) ||
          (((((param_2 == _DAT_00d3ab10 &&
              (piVar2 = *(int **)(param_1 + 0x88), iVar1 = _DAT_00d3ab10, piVar2 != (int *)0x0)) ||
             ((param_2 == _DAT_00d3aab0 &&
              (piVar2 = *(int **)(param_1 + 0x8c), iVar1 = _DAT_00d3aab0, piVar2 != (int *)0x0))))
            || ((((param_2 == _DAT_00d3aad0 &&
                  (piVar2 = *(int **)(param_1 + 0x90), iVar1 = _DAT_00d3aad0, piVar2 != (int *)0x0))
                 || ((param_2 == _DAT_00d3a914 &&
                     (piVar2 = *(int **)(param_1 + 0x94), iVar1 = _DAT_00d3a914,
                     piVar2 != (int *)0x0)))) ||
                ((param_2 == _DAT_00d3aa44 &&
                 (piVar2 = *(int **)(param_1 + 0x98), iVar1 = _DAT_00d3aa44, piVar2 != (int *)0x0)))
                ))) ||
           ((param_2 == _DAT_00d3aae0 &&
            (piVar2 = *(int **)(param_1 + 0x9c), iVar1 = _DAT_00d3aae0, piVar2 != (int *)0x0))))))))
     )) {
    if (param_3 == iVar1) {
      return piVar2;
    }
  }
  else {
    FUN_0092e855(&iStack_8,&param_2);
    if ((iStack_8 == *(int *)(param_1 + 0x11c)) &&
       (FUN_0092e88f(&iStack_8,&param_2), iStack_8 == *(int *)(param_1 + 0x128))) {
      return (int *)0x0;
    }
    piVar2 = *(int **)(iStack_8 + 0x10);
  }
  piVar2 = (int *)(**(code **)(*piVar2 + 0xc))(param_3);
  return piVar2;
}


