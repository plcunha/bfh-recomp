// 006e5f5f FUN_006e5f5f [[006e5f5f, 006e5fc9]]

undefined4 __thiscall FUN_006e5f5f(int param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  float *pfVar4;
  
  piVar1 = *(int **)(param_1 + 0x4c);
  if (piVar1 == (int *)0x0) {
    __0__basic_string_DU__char_traits_D_std__V__allocator_D_2__std__QAE_PBD_Z(&UNK_00dfbeef);
  }
  else {
    iVar2 = (**(code **)(*piVar1 + 0x58))();
    iVar3 = (**(code **)(*piVar1 + 0x58))();
    pfVar4 = (float *)(**(code **)(*piVar1 + 0x58))();
    FUN_008593fe(param_2,&UNK_00dfc9c4,(double)*pfVar4,(double)*(float *)(iVar3 + 4),
                 (double)*(float *)(iVar2 + 8));
  }
  return param_2;
}


