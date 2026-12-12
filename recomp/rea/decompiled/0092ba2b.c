// 0092ba2b FUN_0092ba2b [[0092ba2b, 0092ba63]]

void __thiscall FUN_0092ba2b(int *param_1,char param_2)

{
  int *piVar1;
  
  *(char *)((int)param_1 + 0x16b) = param_2;
  for (piVar1 = (int *)(**(code **)(*param_1 + 0xec))(); piVar1 != (int *)0x0;
      piVar1 = (int *)piVar1[0xe]) {
    (**(code **)(*piVar1 + 0x54))(param_2 != '\0',param_2 == '\0');
  }
  return;
}


