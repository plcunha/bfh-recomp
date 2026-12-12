// 006e5d6b FUN_006e5d6b [[006e5d6b, 006e5da7]]

float10 __fastcall FUN_006e5d6b(undefined4 param_1)

{
  int iVar1;
  char cVar2;
  int extraout_ECX;
  float10 fVar3;
  
  cVar2 = FUN_006e5d4f(param_1);
  if ((cVar2 != '\0') && (*(char *)(extraout_ECX + 0x1e0) != '\0')) {
    iVar1 = *(int *)(extraout_ECX + 0x1a4);
    return (float10)(*(float *)(iVar1 + 0x2cc) * *(float *)(iVar1 + 0x2c4) *
                    *(float *)(iVar1 + 0x2d0));
  }
  fVar3 = (float10)FUN_0092c663();
  return fVar3;
}


