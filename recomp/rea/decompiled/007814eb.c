// 007814eb FUN_007814eb [[007814eb, 0078154c]]

undefined4 __thiscall FUN_007814eb(int param_1,undefined4 param_2)

{
  int *piVar1;
  char cVar2;
  undefined *puVar3;
  float10 fVar4;
  
  piVar1 = *(int **)(param_1 + 0x44);
  if (piVar1 == (int *)0x0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00e33bbe);
    return param_2;
  }
  if (*(int **)(param_1 + 0x4c) != (int *)0x0) {
    cVar2 = (**(code **)(**(int **)(param_1 + 0x4c) + 0x14c))();
    puVar3 = &UNK_00e34128;
    if (cVar2 != '\0') goto LAB_00781518;
  }
  puVar3 = &UNK_00e33bbd;
LAB_00781518:
  fVar4 = (float10)(**(code **)(*piVar1 + 0x40))(puVar3);
  FUN_008593fe(param_2,&UNK_00e3412c,(double)fVar4);
  return param_2;
}


