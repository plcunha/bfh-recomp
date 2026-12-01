#!/bin/bash
# Build /tmp/bfh-f3d from the cached shards (/tmp/bfhobj4) + runtime objects
# (/tmp/bfhrt4).  Only the .c files whose timestamp is newer than their .o are
# recompiled, so an iteration costs seconds.
set -e
cd /root/bfh-work/bfh-runtime
RT=${RT:-/tmp/bfhrt4}     # override to build in an isolated object dir
OBJ=/tmp/bfhobj4
RDXOBJ=${RDXOBJ:-/tmp/rdxobj}     # the lifted RendDX9.dll bodies (sub_0700xxxx)
SWFOBJ=${SWFOBJ:-/tmp/swfobj}     # the lifted SwiffPlayer.dll bodies (swf_sub_0705xxxx:
DPOBJ=${DPOBJ:-/tmp/dpobj}        # dice_py.dll: the embedded CPython 2.3.4 (sub_708xxxxx)
                                  # the front end's Flash player; without it its
                                  # LoadLibraryA fails and the UI create returns 0)
OUT=${OUT:-/tmp/bfh-f3d}
# CARD D: bfh_gl.c replaces bfh_metal_stubs.c (the inert metal_* layer).  The
# cached object of the stub must not survive in $RT, or the link fails on
# duplicate metal_*/ws_* symbols -- the glob picks up every .o in the dir.
rm -f "$RT/bfh_metal_stubs.o"
SRCS="sub_008c23ca_full sub_00401078_full sub_008ba509_full sub_0067b598_full sub_0093f3ce_full sub_0040c059_full sub_004882de_full sub_missing gtrace msvcp_str win32 win32_ext bfh_winsock fileio genexec autotest debug dispatch main mem modheap module overrides vsemu com d3dxpng d3dx_hle shard_crt shard_crt2 shard_extra bfh_stubs bfh_srvimp bfh_f2_stubs bfh_gl bfh_input keyboard dikeys dinput_kbd bfh_easyweb t47_probe pool_rdxwrap pool_camera_probe pool_meshwrap pool_local_probe pool_render_probe pool_campose_probe pool_swfnat pool_presstop pool_walkprobe pool_nilfix pool_mapwrap pool_ter9 pool_treewrap pool_scanprobe pool_listprobe pool_joinprobe pool_screen_probe pool_fparwatch pool_camwrite_probe"
# (card t_cd2ae44f) sub_missing.c é GERADO: funções alcançadas só por vtable,
# listadas em missing_targets.txt (medidas com MISSFILE=1 numa rodada).  O exe
# não tem .reloc, então out/relocs.txt é vazio e o genall não as descobre.
MISSLIST=/root/bfh-work/bfh-runtime/missing_targets.txt
LIFTMISS=/root/bfh-work/nfsu2-web-src/tools/lift_missing.py
if [ -f "$MISSLIST" ]; then
  if [ ! -f sub_missing.c ] || [ "$MISSLIST" -nt sub_missing.c ] || [ "$LIFTMISS" -nt sub_missing.c ]; then
    echo "  lift_missing $MISSLIST"
    ( cd /root/bfh-work/nfsu2-web-src && nice -n 19 .venv/bin/python tools/lift_missing.py "$MISSLIST" \
        /root/bfh-work/bfh-runtime/sub_missing.c )
  fi
fi
# (card t_cd2ae44f) O shard_0010 foi liftado SEM JTSWITCH=1: os 24 alvos da jump
# table do switch em 0x41036c (dentro de sub_00401078) não são blocos da função
# nem funções em g_dtab, e o tail dispatch engolia o evento de menu.  O arquivo
# sub_00401078_full.c é a MESMA função liftada com JTSWITCH=1 (diff: só os 52
# blocos novos).  O símbolo do shard é renomeado UMA vez (o .c gerado não muda,
# md5 d2457f6388efbc8b42ff19f0c91ecee8 intacto), então os call-sites diretos e a
# fntab resolvem para o corpo completo.
SH10=/tmp/bfhobj4/shard_0010.o
if [ -f "$SH10" ]; then
  if [ ! -f "$SH10.pristine" ]; then cp -p "$SH10" "$SH10.pristine"; fi
  if nm "$SH10" | grep -q ' T sub_00401078$'; then
    objcopy --redefine-sym sub_00401078=sub_00401078_partial "$SH10"
    echo "  objcopy $SH10: sub_00401078 -> sub_00401078_partial (jtswitch)"
  fi
fi
# (card t_1842e036) O MESMO tratamento para sub_008ba509, que tem o switch em
# 0x8ba51b (`jmp dword [eax*4+0x8ba581]`): o shard_0033 foi liftado sem
# JTSWITCH=1 e o tail dispatch para 0x008ba55a ia para o dispatcher, que engolia
# o jump de switch e ainda fazia POP32 -- esp=0xffffffa2 e `ret` para 0.
# sub_008ba509_full.c é o mesmo lift com JTSWITCH=1.
SH33=/tmp/bfhobj4/shard_0033.o
if [ -f "$SH33" ]; then
  if [ ! -f "$SH33.pristine" ]; then cp -p "$SH33" "$SH33.pristine"; fi
  if nm "$SH33" | grep -q ' T sub_008ba509$'; then
    objcopy --redefine-sym sub_008ba509=sub_008ba509_partial "$SH33"
    echo "  objcopy $SH33: sub_008ba509 -> sub_008ba509_partial (jtswitch)"
  fi
fi
# (card t_74543221) sub_008c23ca (shard_0000) tem o switch em 0x8c23fa
# (`jmp dword [eax*4+0x8c2496]`); sem JTSWITCH=1 o case 0x8c246c vira DISPATCH_TAIL
# para FORA do lift.  Medido no R83: o accept tipo 2 ("GM: Received host hello.")
# chama 0x8c27de -> 0x8c24b6 -> 0x8c23ca e morre nesse tail dispatch.
# sub_008c23ca_full.c = o mesmo lift com JTSWITCH=1.
SH00=/tmp/bfhobj4/shard_0000.o
if [ -f "$SH00" ]; then
  if [ ! -f "$SH00.pristine" ]; then cp -p "$SH00" "$SH00.pristine"; fi
  if nm "$SH00" | grep -q ' T sub_008c23ca$'; then
    objcopy --redefine-sym sub_008c23ca=sub_008c23ca_partial "$SH00"
    echo "  objcopy $SH00: sub_008c23ca -> sub_008c23ca_partial (jtswitch)"
  fi
fi
# (card t_b402c487) sub_004b398b e' o unico caminho de erro do EABackend:
# sub_004b398b(this, code, std::string *msg) grava o codigo em this+0x10 e a
# mensagem em this+0x20, e o registro de erro (sub_00489dc4) serializa os dois.
# O call site e' DIRETO (o lift o transforma em chamada C), entao dispatch_patch
# nao o intercepta: o simbolo e' renomeado e bfh_easyweb.c fornece um wrapper que
# imprime codigo + mensagem antes de chamar o corpo liftado.
SH25=/tmp/bfhobj4/shard_0025.o
if [ -f "$SH25" ]; then
  if [ ! -f "$SH25.pristine" ]; then cp -p "$SH25" "$SH25.pristine"; fi
  if nm "$SH25" | grep -q ' T sub_004b398b$'; then
    objcopy --redefine-sym sub_004b398b=sub_004b398b_lifted "$SH25"
    echo "  objcopy $SH25: sub_004b398b -> sub_004b398b_lifted (backend error hook)"
  fi
fi
# (card t_55f6fb55) sub_004b43b6 = a MAQUINA DE ESTADOS do EABackend (tick do
# EABackend chama DIRETO em 0x4b49a0; dispatch_patch nao pega call rel32).
# O shard renomeia e pool_local_probe.c fornece o wrapper que mede
# estado/flags antes de chamar o corpo liftado.
SH39=/tmp/bfhobj4/shard_0039.o
if [ -f "$SH39" ]; then
  if [ ! -f "$SH39.pristine" ]; then cp -p "$SH39" "$SH39.pristine"; fi
  if nm "$SH39" | grep -q ' T sub_004b43b6$'; then
    objcopy --redefine-sym sub_004b43b6=sub_004b43b6_lifted "$SH39"
    echo "  objcopy $SH39: sub_004b43b6 -> sub_004b43b6_lifted (EABackend state machine)"
  fi
fi
# (card t_d0c61f18) sub_004882de = a COLETA de views do frame (431 insns).  A
# copia em sub_004882de_full.c (tools/gen_4882de_full.py) tem o probe
# COLLECTDBG, que mede o vetor que o servico "Renderer" preenche em
# [mgr+0x10..+0x14) ANTES do laco de 0x4880dd -- a duvida "existe outra fonte
# de view alem do Player?" (o vetor so' pode ser lido DENTRO de 0x4882de, porque
# 0x4886b5 o limpa no fim do frame).  O corpo do shard vira _partial.
SH30C=/tmp/bfhobj4/shard_0030.o
if [ -f "$SH30C" ]; then
  if [ ! -f "$SH30C.pristine" ]; then cp -p "$SH30C" "$SH30C.pristine"; fi
  if nm "$SH30C" | grep -q ' T sub_004882de$'; then
    objcopy --redefine-sym sub_004882de=sub_004882de_partial "$SH30C"
    echo "  objcopy $SH30C: sub_004882de -> sub_004882de_partial (collect probe)"
  fi
fi
# (card t_c722120a) sub_0093f3ce tem corpo proprio em sub_0093f3ce_full.c; o
# shard_0011 define o mesmo simbolo.  Sem este rename o link limpo morre em
# "multiple definition of sub_0093f3ce" (a arvore antiga tinha o rename a mao).
SH93=/tmp/bfhobj4/shard_0011.o
if [ -f "$SH93" ]; then
  if [ ! -f "$SH93.pristine" ]; then cp -p "$SH93" "$SH93.pristine"; fi
  if nm "$SH93" | grep -q ' T sub_0093f3ce$'; then
    objcopy --redefine-sym sub_0093f3ce=sub_0093f3ce_partial "$SH93"
    echo "  objcopy $SH93: sub_0093f3ce -> sub_0093f3ce_partial (full body)"
  fi
fi

# (card t_926a4937) sub_0040a615 e' o hostServer(level, gamemode): o
# startTutorial descarta o retorno, entao o simbolo e' renomeado e
# bfh_easyweb.c fornece um wrapper que imprime level/mode e o eax.
if nm "$SH25" | grep -q ' T sub_0040a615$'; then
  objcopy --redefine-sym sub_0040a615=sub_0040a615_lifted "$SH25"
  echo "  objcopy $SH25: sub_0040a615 -> sub_0040a615_lifted (hostServer hook)"
fi

# (card t_45f49459) 0x82bfa5 = NetClient::connectStep.  O call em 0x82c4ff e'
# DIRETO (e8 a1 fa ff ff), entao dispatch_patch nunca o intercepta.  O simbolo
# e' renomeado e win32_ext.c fornece o wrapper que diz QUAL das duas saidas
# `push 4` disparou (+ o hook do objeto de endereco para o datagrama).
# Knobs: NCDBG=1, NCSEND=1.
SH12=/tmp/bfhobj4/shard_0012.o
if [ -f "$SH12" ]; then
  if [ ! -f "$SH12.pristine" ]; then cp -p "$SH12" "$SH12.pristine"; fi
  if nm "$SH12" | grep -q ' T sub_0082bfa5$'; then
    objcopy --redefine-sym sub_0082bfa5=sub_0082bfa5_lifted "$SH12"
    echo "  objcopy $SH12: sub_0082bfa5 -> sub_0082bfa5_lifted (NetClient step hook)"
  fi
fi

# (card t_b2dab3d3) quatro corpos do shard 0x4b (e o read-point do
# SettingsRepostitory, 0x856cb8 no shard_0004) sao chamados DIRETO (call/jmp
# rel32 -> chamada C depois do lift), entao dispatch_patch nao os ve.  Renomear
# deixa os wrappers de pool_local_probe.c no simbolo, e ambos os caminhos
# (chamada direta e fntab) passam por eles.
for spec in "0035:sub_004b3dfd:vt58-notify" \
            "0045:sub_004b480c:vt3c-conta-logada" \
            "0046:sub_004b4863:vt5c-soldado-logado" \
            "0004:sub_00856cb8:repo-getString"; do
  sh=/tmp/bfhobj4/shard_${spec%%:*}.o
  rest=${spec#*:}; sym=${rest%%:*}; why=${rest#*:}
  [ -f "$sh" ] || continue
  if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
  if nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted ($why hook)"
  fi
done

# (card t_51ab1fc5) Os dois handlers do NPP e o respondedor do CHALLENGE sao
# chamados DIRETO do laco do step (0x82c1d2/0x82c1db/0x82bf50), entao so' um
# wrapper de simbolo os mede.  shard_0011.o = 0x82bec6 (CHALLENGE),
# shard_0058.o = 0x82b2d8 (ACCEPT), shard_0059.o = 0x82b363 (respondedor).
# Knob NPPH=1 (OFF por padrao); sem ele os wrappers so' repassam.
for spec in "0011:sub_0082bec6:CHALLENGE" "0058:sub_0082b2d8:ACCEPT" "0059:sub_0082b363:resposta"; do
  sh=/tmp/bfhobj4/shard_${spec%%:*}.o
  rest=${spec#*:}; sym=${rest%%:*}; why=${rest#*:}
  [ -f "$sh" ] || continue
  if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
  if nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted ($why hook)"
  fi
done

# (card t_f2c3a270) 0x82b82f = montador do datagrama de connect (bit writer +
# magic 0x1002 + 2 blocos de 0x100 bits).  Chamado DIRETO de 0x82c0ec
# (e8 3e f7 ff ff), entao o simbolo e' renomeado e win32_ext.c fornece o
# wrapper que despeja campos e estado do writer.  Knob: NCMSG=1.
SH05=/tmp/bfhobj4/shard_0005.o
if [ -f "$SH05" ]; then
  if [ ! -f "$SH05.pristine" ]; then cp -p "$SH05" "$SH05.pristine"; fi
  if nm "$SH05" | grep -q ' T sub_0082b82f$'; then
    objcopy --redefine-sym sub_0082b82f=sub_0082b82f_lifted "$SH05"
    echo "  objcopy $SH05: sub_0082b82f -> sub_0082b82f_lifted (NetClient packet builder hook)"
  fi
fi

# (card t_f1923052) 0x8b9ae9 (GameManager::createConnection) e 0x8ec8ce (init da
# conexao) sao chamados DIRETO (e8 de 0x8ba16d e de 0x8b9b3c, ambos no
# shard_0005), entao dispatch_patch nao os ve: o knob NETCHAIN mede os
# argumentos na ENTRADA com wrappers de simbolo (win32_ext.c).  Os testes de
# `$` mantem o build idempotente (2a rodada nao tenta renomear de novo).
if [ -f "$SH05" ] && nm "$SH05" | grep -q ' T sub_008b9ae9$'; then
  objcopy --redefine-sym sub_008b9ae9=sub_008b9ae9_lifted "$SH05"
  echo "  objcopy $SH05: sub_008b9ae9 -> sub_008b9ae9_lifted (createConnection hook)"
fi
if [ -f "$SH33" ] && nm "$SH33" | grep -q ' T sub_008ec8ce$'; then
  objcopy --redefine-sym sub_008ec8ce=sub_008ec8ce_lifted "$SH33"
  echo "  objcopy $SH33: sub_008ec8ce -> sub_008ec8ce_lifted (connection init hook)"
fi

# (card t_2614471c) O caminho do JOIN: 0x8b9a88 (createAndStart), 0x8b9f6c
# (criador interno da entrada 0x8ba30f), 0x8e9f2f (START: estado 1 + op
# assincrono no ServiceHub) e 0x8e9461 (callback enfileirado) sao chamados
# DIRETO, e 0x8f9094 (o POST do runner [hub+0xe4]->vt[2]) por ponteiro de
# vtable.  Renomear o corpo liftado deixa o wrapper de win32_ext.c no simbolo,
# entao os dois caminhos (call direto e fntab) imprimem com NETCHAIN=1.
for spec in "0004:sub_008b9a88:joinCreateAndStart" \
            "0015:sub_008b9f6c:joinCreator" \
            "0031:sub_008e9f2f:joinStart" \
            "0008:sub_008e9461:joinCallback" \
            "0061:sub_008f9094:jobPost"; do
  sh=/tmp/bfhobj4/shard_${spec%%:*}.o
  sym=${spec#*:}; sym=${sym%%:*}
  if [ -f "$sh" ] && nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted ($(echo "$spec" | sed 's/^[^:]*:[^:]*://'))"
  fi
done

# (card t_d200d196) 0x8db89f e' o transport->vt[0x30] que 0x8e9461 chama no
# caminho "queued" (o envio da conclusao do op ao transporte do ServiceHub).
# E' alcancado por ponteiro de vtable -> objcopy + wrapper com NETCHAIN/NETOPIMPL.
SH32D=/tmp/bfhobj4/shard_0032.o
if [ -f "$SH32D" ]; then
  if [ ! -f "$SH32D.pristine" ]; then cp -p "$SH32D" "$SH32D.pristine"; fi
  if nm "$SH32D" | grep -q ' T sub_008db89f$'; then
    objcopy --redefine-sym sub_008db89f=sub_008db89f_lifted "$SH32D"
    echo "  objcopy $SH32D: sub_008db89f -> sub_008db89f_lifted (transport vt[0x30])"
  fi
fi

# (card t_d200d196) 0x8eb6d0 = handler do TID 9 ("GM: Received join complete for
# player %i.", string 0xe92a1c): e' ele que grava ESTADO 5.  Chamado pelo
# dispatcher do ServiceHub por ponteiro -> objcopy + wrapper.
SH11=/tmp/bfhobj4/shard_0011.o
if [ -f "$SH11" ]; then
  if [ ! -f "$SH11.pristine" ]; then cp -p "$SH11" "$SH11.pristine"; fi
  if nm "$SH11" | grep -q ' T sub_008eb6d0$'; then
    objcopy --redefine-sym sub_008eb6d0=sub_008eb6d0_lifted "$SH11"
    echo "  objcopy $SH11: sub_008eb6d0 -> sub_008eb6d0_lifted (TID 9 / estado 5)"
  fi
fi

# (card t_0c179675) 0x787765: o "get connection" do NetClient.  O lift compila o
# `call 0x787765` de 0x7877d8 como CHAMADA C DIRETA em shard_0001.c
# (`PUSH32(0x7877dd); sub_00787765(c)`), entao dispatch_patch/GTRACE nunca o
# veem -- foi por isso que o R80 mediu "0 ocorrencias" com o gate aberto.  O
# corpo e' renomeado e win32_ext.c ocupa o nome com um wrapper que conta
# (NETCHAIN=1 imprime).
SH63NC=/tmp/bfhobj4/shard_0063.o
if [ -f "$SH63NC" ]; then
  if [ ! -f "$SH63NC.pristine" ]; then cp -p "$SH63NC" "$SH63NC.pristine"; fi
  if nm "$SH63NC" | grep -q ' T sub_00787765$'; then
    objcopy --redefine-sym sub_00787765=sub_00787765_lifted "$SH63NC"
    echo "  objcopy $SH63NC: sub_00787765 -> sub_00787765_lifted (0x787765 hook)"
  fi
fi

# (card t_049ea7d0) A MATERIALIZACAO do transporte ([conn+0x164]): os quatro
# niveis da cadeia 0x8edcc7 -> driver->vt[0x10] (factory 0x8f0b64) ->
# 0x8cbd8e (alocador) -> 0x8efc7f (ctor) sao medidos por wrappers de simbolo
# (win32_ext.c, knob NETTRANS=1).  Cada um esta em um shard diferente e e'
# chamado DIRETO em pelo menos um caminho, entao os corpos sao renomeados.
for spec in "0007:sub_008e9365:systemDispatch" \
            "0040:sub_008c2c8f:dispatchTypeRead" \
            "0018:sub_008e66b8:dispatchThunk" \
            "0059:sub_008edcc7:transportCreator" \
            "0028:sub_008f0b64:transportFactory" \
            "0010:sub_008efc7f:transportCtor" \
            "0054:sub_008cbd8e:transportNew"; do
  sh=/tmp/bfhobj4/shard_${spec%%:*}.o
  sym=${spec#*:}; sym=${sym%%:*}
  if [ -f "$sh" ] && nm "$sh" | grep -q " T $sym\$"; then
    if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted ($(echo "$spec" | sed 's/^[^:]*:[^:]*://'))"
  fi
done

# (card t_b402c487) sub_0068809c e' o parse do corpo Magma (TiXml): grava o
# codigo do erro em this+0x8 (6000 sem documento, 6001 parse, 6003 sem
# <success>, 6004 raiz sem texto).  Direto no call site -> objcopy + wrapper.
SH51=/tmp/bfhobj4/shard_0051.o
if [ -f "$SH51" ]; then
  if [ ! -f "$SH51.pristine" ]; then cp -p "$SH51" "$SH51.pristine"; fi
  if nm "$SH51" | grep -q ' T sub_0068809c$'; then
    objcopy --redefine-sym sub_0068809c=sub_0068809c_lifted "$SH51"
    echo "  objcopy $SH51: sub_0068809c -> sub_0068809c_lifted (magma parse hook)"
  fi
fi

# (card t_b906c2d9) sub_008606df e' o vt+0x40 do gerenciador de entradas
# [0x11df160]: recebe a Key e resolve o id no vetor this+0x24.  Chamado por
# ponteiro de vtable (0x408f22 `call *0x40(%edx)`), entao o simbolo e'
# renomeado e bfh_easyweb.c fornece um wrapper que despeja a Key + o vetor.
# Knob: ARCHDBG=1.
if nm "$SH51" | grep -q ' T sub_008606df$'; then
  objcopy --redefine-sym sub_008606df=sub_008606df_lifted "$SH51"
  echo "  objcopy $SH51: sub_008606df -> sub_008606df_lifted (arch registry hook)"
fi

# (card t_b906c2d9) degraus do start do servidor: 0x408d3b (start), 0x4e9503
# (GameServer::init, vt+0x14 do objeto "Game") e 0x4f0345 (vt+0xc que recebe
# 0x1d4c1).  Renomeados para wrappers que imprimem o retorno.  Knob: SRVDBG=1.
SH6=/tmp/bfhobj4/shard_0006.o
if [ -f "$SH6" ] && nm "$SH6" | grep -q ' T sub_00408d3b$'; then
  objcopy --redefine-sym sub_00408d3b=sub_00408d3b_lifted "$SH6"
  echo "  objcopy $SH6: sub_00408d3b -> sub_00408d3b_lifted (server start hook)"
fi
SH15=/tmp/bfhobj4/shard_0015.o
# (card t_69ad9b7b) sub_009cefde = o corpo do EXE que faz
# `call [[this+0x6e0]]->vt[0x60]` (return address 0x9cf02e): configura a basis
# do RenderView com a matriz de 4x4 montada na pilha.  Renomeado para
# `_lifted` sob um wrapper em pool_campose_probe.c (knobs CPDEF/CPGATE) -- o
# wrapper intercepta TODOS os callers, diretos e virtuais.
SH63=/tmp/bfhobj4/shard_0063.o
if [ -f "$SH63" ]; then
  if [ ! -f "$SH63.pristine" ]; then cp -p "$SH63" "$SH63.pristine"; fi
  if nm "$SH63" | grep -q ' T sub_009cefde$'; then
    objcopy --redefine-sym sub_009cefde=sub_009cefde_lifted "$SH63"
    echo "  objcopy $SH63: sub_009cefde -> sub_009cefde_lifted (camera basis hook)"
  fi
fi
# (card t_69ad9b7b) os dois elos que FORNECEM a matriz da view do mundo:
#   0x473d18 = Matrix4::fromTransform (copia as 4 linhas de um transform)
#   0x6b946a = Player::vt[0x1e8] (getter da camera do jogador local)
for pair in "shard_0045.o:sub_00473d18" "shard_0030.o:sub_006b946a"; do
  so=${pair%%:*}; sym=${pair##*:}
  if [ -f "/tmp/bfhobj4/$so" ]; then
    if [ ! -f "/tmp/bfhobj4/$so.pristine" ]; then cp -p "/tmp/bfhobj4/$so" "/tmp/bfhobj4/$so.pristine"; fi
    if nm "/tmp/bfhobj4/$so" | grep -q " T $sym\$"; then
      objcopy --redefine-sym "$sym=${sym}_lifted" "/tmp/bfhobj4/$so"
      echo "  objcopy $so: $sym -> ${sym}_lifted (matriz/camera hook)"
    fi
  fi
done
if [ -f "$SH15" ] && nm "$SH15" | grep -q ' T sub_004e54c0$'; then
  if [ ! -f "$SH15.pristine" ]; then cp -p "$SH15" "$SH15.pristine"; fi
  objcopy --redefine-sym sub_004e54c0=sub_004e54c0_lifted "$SH15"
  echo "  objcopy $SH15: sub_004e54c0 -> sub_004e54c0_lifted (GameServer::start hook)"
fi
# (card t_faec1773) sub_0048e15d = MapList::add(level, mode, maxplayers, flag):
# DEBUG, so' mede quem tenta inserir mapa na maplist e com que resultado.
SH3B=/tmp/bfhobj4/shard_0003.o
if [ -f "$SH3B" ]; then
  if [ ! -f "$SH3B.pristine" ]; then cp -p "$SH3B" "$SH3B.pristine"; fi
  if nm "$SH3B" | grep -q ' T sub_0048e15d$'; then
    objcopy --redefine-sym sub_0048e15d=sub_0048e15d_lifted "$SH3B"
    echo "  objcopy $SH3B: sub_0048e15d -> sub_0048e15d_lifted (MapList::add hook)"
  fi
fi
# (card t_faec1773) sub_0048d150 = MapList::find(level, mode): diz se o
# registro do nivel (ModInfo) ja' tem aquele modo.
SH43B=/tmp/bfhobj4/shard_0043.o
if [ -f "$SH43B" ]; then
  if [ ! -f "$SH43B.pristine" ]; then cp -p "$SH43B" "$SH43B.pristine"; fi
  if nm "$SH43B" | grep -q ' T sub_0048d150$'; then
    objcopy --redefine-sym sub_0048d150=sub_0048d150_lifted "$SH43B"
    echo "  objcopy $SH43B: sub_0048d150 -> sub_0048d150_lifted (MapList::find hook)"
  fi
fi
# (card t_3f91fbec) probes do caminho "quem carrega o mapa": o advance da
# maplist (0x48e0d1), o current(&str) (0x48dad6) e o Game::loadLevel (0x4e8f5f,
# o vt+0x20 do objeto "Game").  Knob: SRVDBG=1.
SH54=/tmp/bfhobj4/shard_0054.o
if [ -f "$SH54" ]; then
  if [ ! -f "$SH54.pristine" ]; then cp -p "$SH54" "$SH54.pristine"; fi
  if nm "$SH54" | grep -q ' T sub_0048dad6$'; then
    objcopy --redefine-sym sub_0048dad6=sub_0048dad6_lifted "$SH54"
    echo "  objcopy $SH54: sub_0048dad6 -> sub_0048dad6_lifted (maplist current hook)"
  fi
fi
SH0M=/tmp/bfhobj4/shard_0000.o
if [ -f "$SH0M" ]; then
  if [ ! -f "$SH0M.pristine" ]; then cp -p "$SH0M" "$SH0M.pristine"; fi
  if nm "$SH0M" | grep -q ' T sub_0048e0d1$'; then
    objcopy --redefine-sym sub_0048e0d1=sub_0048e0d1_lifted "$SH0M"
    echo "  objcopy $SH0M: sub_0048e0d1 -> sub_0048e0d1_lifted (maplist advance hook)"
  fi
fi
SH24=/tmp/bfhobj4/shard_0024.o
if [ -f "$SH24" ]; then
  if [ ! -f "$SH24.pristine" ]; then cp -p "$SH24" "$SH24.pristine"; fi
  if nm "$SH24" | grep -q ' T sub_004e8f5f$'; then
    objcopy --redefine-sym sub_004e8f5f=sub_004e8f5f_lifted "$SH24"
    echo "  objcopy $SH24: sub_004e8f5f -> sub_004e8f5f_lifted (Game::loadLevel hook)"
  fi
fi
# (card t_3f91fbec) 0x48f30f = builder do elemento da maplist (copia level+mode
# para o temp de 0x54) e 0x48f20f = a copia do temp para o bloco do deque.
# Sao eles que dizem por que o elemento nasce com os strings vazios.
SH49=/tmp/bfhobj4/shard_0049.o
if [ -f "$SH49" ]; then
  if [ ! -f "$SH49.pristine" ]; then cp -p "$SH49" "$SH49.pristine"; fi
  if nm "$SH49" | grep -q ' T sub_0048f30f$'; then
    objcopy --redefine-sym sub_0048f30f=sub_0048f30f_lifted "$SH49"
    echo "  objcopy $SH49: sub_0048f30f -> sub_0048f30f_lifted (maplist entry ctor hook)"
  fi
fi
SH44=/tmp/bfhobj4/shard_0044.o
if [ -f "$SH44" ]; then
  if [ ! -f "$SH44.pristine" ]; then cp -p "$SH44" "$SH44.pristine"; fi
  if nm "$SH44" | grep -q ' T sub_0048f20f$'; then
    objcopy --redefine-sym sub_0048f20f=sub_0048f20f_lifted "$SH44"
    echo "  objcopy $SH44: sub_0048f20f -> sub_0048f20f_lifted (maplist elem copy hook)"
  fi
fi
SH47=/tmp/bfhobj4/shard_0047.o
if [ -f "$SH47" ]; then
  if [ ! -f "$SH47.pristine" ]; then cp -p "$SH47" "$SH47.pristine"; fi
  if nm "$SH47" | grep -q ' T sub_0051415e$'; then
    objcopy --redefine-sym sub_0051415e=sub_0051415e_lifted "$SH47"
    echo "  objcopy $SH47: sub_0051415e -> sub_0051415e_lifted (startLevel hook)"
  fi
fi
SH3M=/tmp/bfhobj4/shard_0003.o
if [ -f "$SH3M" ] && nm "$SH3M" | grep -q ' T sub_00805922$'; then
  if [ ! -f "$SH3M.pristine" ]; then cp -p "$SH3M" "$SH3M.pristine"; fi
  objcopy --redefine-sym sub_00805922=sub_00805922_lifted "$SH3M"
  echo "  objcopy $SH3M: sub_00805922 -> sub_00805922_lifted (archive mount hook)"
fi
# (card t_ff5db702) 0x804dc2 = FileManager::open (vt+0x50), 0x836b38 = o teste
# "existe" do objeto de filesystem do FileManager (vt+0x1c).  Dizem por que o
# caminho do nivel nao resolve nas search paths.  Knob: FILEDBG=1.
# (card t_4bd294c1) sub_006d7951 e' a recursao de std::_Tree::_Erase que estoura
# a pilha no join (presents=401).  A chamada recursiva e' um call C DIRETO para
# o proprio simbolo dentro do shard, entao renomear a definicao faz o laco
# passar pelo wrapper de pool_treewrap.c (que conta profundidade, prova o ciclo
# e corta no TREE_CAP).  Knob: TREE1=1.
SH54T=/tmp/bfhobj4/shard_0054.o
if [ -f "$SH54T" ] && nm "$SH54T" | grep -q ' T sub_006d7951$'; then
  if [ ! -f "$SH54T.pristine" ]; then cp -p "$SH54T" "$SH54T.pristine"; fi
  objcopy --redefine-sym sub_006d7951=sub_006d7951_lifted "$SH54T"
  echo "  objcopy $SH54T: sub_006d7951 -> sub_006d7951_lifted (tree erase hook)"
fi
SH54=/tmp/bfhobj4/shard_0054.o
if [ -f "$SH54" ] && nm "$SH54" | grep -q ' T sub_00804dc2$'; then
  if [ ! -f "$SH54.pristine" ]; then cp -p "$SH54" "$SH54.pristine"; fi
  objcopy --redefine-sym sub_00804dc2=sub_00804dc2_lifted "$SH54"
  echo "  objcopy $SH54: sub_00804dc2 -> sub_00804dc2_lifted (FileManager::open hook)"
fi
# (card t_698a6c10) 0x804abf = FileManager::vt+0x18, o metodo que o OldConsole
# usa para ABRIR um .con de script (0x81f407 -> vt+0x18(path,2,0,2)).  Sem
# wrapper, "o script nao abre" e "abriu e nao executou" sao indistinguiveis no
# log (o vt+0x50 so cobre dados).  Knob: SCRDBG=1.
SH53=/tmp/bfhobj4/shard_0053.o
if [ -f "$SH53" ] && nm "$SH53" | grep -q ' T sub_00804abf$'; then
  if [ ! -f "$SH53.pristine" ]; then cp -p "$SH53" "$SH53.pristine"; fi
  objcopy --redefine-sym sub_00804abf=sub_00804abf_lifted "$SH53"
  echo "  objcopy $SH53: sub_00804abf -> sub_00804abf_lifted (console script open hook)"
fi
SH52=/tmp/bfhobj4/shard_0052.o
if [ -f "$SH52" ] && nm "$SH52" | grep -q ' T sub_00836b38$'; then
  if [ ! -f "$SH52.pristine" ]; then cp -p "$SH52" "$SH52.pristine"; fi
  objcopy --redefine-sym sub_00836b38=sub_00836b38_lifted "$SH52"
  echo "  objcopy $SH52: sub_00836b38 -> sub_00836b38_lifted (fs exists hook)"
fi
# (card t_5b4f909d) 0x80d9e1 = Console::vt+0x8 = o EXECUTOR do texto de script:
# 0x80c9f7 chama [console]->vt+0x8(buffer, ...) e 0x80d9e1 monta o
# istringstream (0x12b9538) e cai no laco de getline em 0x80de28.  O endereco
# 0x80da32 que o card supunha ser "o interpretador" e' so o RETURN ADDRESS
# dessa chamada de ctor dentro dele -- GTRACE=0080da32 nunca dispara.
# Knob: EXECDBG=1.
SH31=/tmp/bfhobj4/shard_0031.o
if [ -f "$SH31" ] && nm "$SH31" | grep -q ' T sub_0080d9e1$'; then
  if [ ! -f "$SH31.pristine" ]; then cp -p "$SH31" "$SH31.pristine"; fi
  objcopy --redefine-sym sub_0080d9e1=sub_0080d9e1_lifted "$SH31"
  echo "  objcopy $SH31: sub_0080d9e1 -> sub_0080d9e1_lifted (console executeBuffer hook)"
fi
# (card t_97049c84) 0x80a45a = Console::execLine (uma linha de .con).  O call em
# 0x80dbba e' DIRETO (e8 9b c8 ff ff), entao `GTRACE=0080a45a` (o instrumento que
# o card pedia) NUNCA dispara: dispatch_patch so' cobre o caminho indireto.  O
# corpo do shard_0017 e' renomeado e bfh_easyweb.c fornece o wrapper que conta e
# imprime a linha + o retorno.  Knob: LINEDBG=1|2 (+LINEDBG_F, LINEDBG_MAX).
SH17L=/tmp/bfhobj4/shard_0017.o
if [ -f "$SH17L" ] && nm "$SH17L" | grep -q ' T sub_0080a45a$'; then
  if [ ! -f "$SH17L.pristine" ]; then cp -p "$SH17L" "$SH17L.pristine"; fi
  objcopy --redefine-sym sub_0080a45a=sub_0080a45a_lifted "$SH17L"
  echo "  objcopy $SH17L: sub_0080a45a -> sub_0080a45a_lifted (console execLine hook)"
fi
# (card t_97049c84) 0x863cc4 = o LOOKUP do registro de comandos do console
# (find(out, name); key = *out + *name no std::map de this+0xc).  Chamado de
# 0x80b210 por call DIRETO.  DCON (que ja existia) lia `ebp+8` ANTES do
# __SEH_prolog4 -- ou seja o frame do chamador -- e por isso imprimia
# `lookup "" . ""` para tudo.  Wrapper novo: FINDDBG=1|2.
SH15F=/tmp/bfhobj4/shard_0015.o
if [ -f "$SH15F" ] && nm "$SH15F" | grep -q ' T sub_00863cc4$'; then
  if [ ! -f "$SH15F.pristine" ]; then cp -p "$SH15F" "$SH15F.pristine"; fi
  objcopy --redefine-sym sub_00863cc4=sub_00863cc4_lifted "$SH15F"
  echo "  objcopy $SH15F: sub_00863cc4 -> sub_00863cc4_lifted (console command find hook)"
fi
# (card t_97049c84) 0x809514 = o SPLITTER de argumentos do Console (knob SDBG),
# chamado DIRETO de 0x80aa5d.  Devolve -1 quando um token sai vazio -- e' o que
# faz 0x80a45a devolver 2 ("linha nao aplicada") sem mensagem.
SH01S=/tmp/bfhobj4/shard_0001.o
if [ -f "$SH01S" ] && nm "$SH01S" | grep -q ' T sub_00809514$'; then
  if [ ! -f "$SH01S.pristine" ]; then cp -p "$SH01S" "$SH01S.pristine"; fi
  objcopy --redefine-sym sub_00809514=sub_00809514_lifted "$SH01S"
  echo "  objcopy $SH01S: sub_00809514 -> sub_00809514_lifted (console splitArgs hook)"
fi
# (card t_5b4f909d) 0x80c2c1 = Console::vt+0x24 = loadScript(path, metodo, 6 args).
# O 2o argumento e' "host" ou "client", decidido em 0x514d8b..0x514da1 por
# [levelmgr]->vt+0x158; os 62 Object.create do GamePlayObjects.con estao dentro
# de `if v_arg1 == host`, entao numa rodada CLIENTE eles sao pulados pelo proprio
# script.  Knob FORCEHOST=1 reescreve esse argumento para "host" nos scripts de
# GameModes/ (2 = em todo .con) para medir a cadeia de entidades inteira.
SH61=/tmp/bfhobj4/shard_0061.o
if [ -f "$SH61" ] && nm "$SH61" | grep -q ' T sub_0080c2c1$'; then
  if [ ! -f "$SH61.pristine" ]; then cp -p "$SH61" "$SH61.pristine"; fi
  objcopy --redefine-sym sub_0080c2c1=sub_0080c2c1_lifted "$SH61"
  echo "  objcopy $SH61: sub_0080c2c1 -> sub_0080c2c1_lifted (console loadScript FORCEHOST hook)"
fi
SH47=/tmp/bfhobj4/shard_0047.o
if [ -f "$SH47" ]; then
  if [ ! -f "$SH47.pristine" ]; then cp -p "$SH47" "$SH47.pristine"; fi
  if nm "$SH47" | grep -q ' T sub_0080461a$'; then
    objcopy --redefine-sym sub_0080461a=sub_0080461a_lifted "$SH47"
    echo "  objcopy $SH47: sub_0080461a -> sub_0080461a_lifted (FileManager archive-handler try hook)"
  fi
fi
SH49B=/tmp/bfhobj4/shard_0049.o
if [ -f "$SH49B" ]; then
  if [ ! -f "$SH49B.pristine" ]; then cp -p "$SH49B" "$SH49B.pristine"; fi
  if nm "$SH49B" | grep -q ' T sub_008418a2$'; then
    objcopy --redefine-sym sub_008418a2=sub_008418a2_lifted "$SH49B"
    echo "  objcopy $SH49B: sub_008418a2 -> sub_008418a2_lifted (ZipArchiveHandler open hook)"
  fi
fi
SH57=/tmp/bfhobj4/shard_0057.o
if [ -f "$SH57" ] && nm "$SH57" | grep -q ' T sub_00515578$'; then
  if [ ! -f "$SH57.pristine" ]; then cp -p "$SH57" "$SH57.pristine"; fi
  objcopy --redefine-sym sub_00515578=sub_00515578_lifted "$SH57"
  echo "  objcopy $SH57: sub_00515578 -> sub_00515578_lifted (loadTemplates hook)"
fi
SH20=/tmp/bfhobj4/shard_0020.o
if [ -f "$SH20" ] && nm "$SH20" | grep -q ' T sub_00452f30$'; then
  objcopy --redefine-sym sub_00452f30=sub_00452f30_lifted "$SH20"
  echo "  objcopy $SH20: sub_00452f30 -> sub_00452f30_lifted (srv 0x452f30 hook)"
fi
SH26=/tmp/bfhobj4/shard_0026.o
if [ -f "$SH26" ] && nm "$SH26" | grep -q ' T sub_004e9503$'; then
  objcopy --redefine-sym sub_004e9503=sub_004e9503_lifted "$SH26"
  echo "  objcopy $SH26: sub_004e9503 -> sub_004e9503_lifted (GameServer init hook)"
fi
SH19=/tmp/bfhobj4/shard_0019.o
if [ -f "$SH19" ] && nm "$SH19" | grep -q ' T sub_004f0345$'; then
  objcopy --redefine-sym sub_004f0345=sub_004f0345_lifted "$SH19"
  echo "  objcopy $SH19: sub_004f0345 -> sub_004f0345_lifted (gameserver vt+0xc hook)"
fi

# (card t_a57c9794) NOTA: os wrappers de diagnostico EBXTRACE (sub_004010d2 =
# thunk `jmp 0x402f3a` = operator<<(ostream&,const char*) e sub_008adfff =
# __SEH_epilog4) existiram so para medir a perda do ebx dentro do startLevel e
# foram REMOVIDOS: com eles o shutdown do front end morria em 0x4024c0.  Nada a
# renomear aqui; a evidencia dos wrappers esta em R63_EVIDENCIA.md §2.2.

# (card t_b906c2d9) sub_00860386 = vt+0x30 do registro de entradas: acha pelo
# id e chama a fn da entrada.  E' o caminho do Key "Game"
# (id2=0x1d8aa dice.bf.gameServer, arg2=0x1d4c0).  Knob: ARCHDBG=1.
SH39=/tmp/bfhobj4/shard_0039.o
if [ -f "$SH39" ]; then
  if [ ! -f "$SH39.pristine" ]; then cp -p "$SH39" "$SH39.pristine"; fi
  if nm "$SH39" | grep -q ' T sub_00860386$'; then
    objcopy --redefine-sym sub_00860386=sub_00860386_lifted "$SH39"
    echo "  objcopy $SH39: sub_00860386 -> sub_00860386_lifted (arch vt+0x30 hook)"
  fi
fi

# (card t_b402c487) TiXml por dentro: sub_00785022 e' o Parse(const char*) e
# sub_007825da o seu resultado (0 = sem erro).  Wrappers imprimem o texto e o
# retorno -- e' o que diz se o corpo Magma chega ao parser intacto.
SH9=/tmp/bfhobj4/shard_0009.o
if [ -f "$SH9" ]; then
  if [ ! -f "$SH9.pristine" ]; then cp -p "$SH9" "$SH9.pristine"; fi
  if nm "$SH9" | grep -q ' T sub_007825da$'; then
    objcopy --redefine-sym sub_007825da=sub_007825da_lifted "$SH9"
    echo "  objcopy $SH9: sub_007825da -> sub_007825da_lifted (tixml result hook)"
  fi
fi
# (card t_99a31d03) sub_0040c059 e' a funcao que monta a tabela de comandos do
# console e imprime a ajuda: o lift do shard_0046 saiu SEM JTSWITCH=1 e o case
# 0x40d2ce (dentro do switch da ajuda) virou "[missing] tail dispatch a
# 0x0040d2ce" -- `+help` na linha de comando mostrava a caixa de mensagem com
# lixo e caia em TerminateProcess.  sub_0040c059_full.c e' a MESMA funcao
# liftada com JTSWITCH=1 (274 blocos vs 210; 386 labels L_0040xxxx, incluindo
# L_0040d2ce).
SH46=/tmp/bfhobj4/shard_0046.o
if [ -f "$SH46" ]; then
  if [ ! -f "$SH46.pristine" ]; then cp -p "$SH46" "$SH46.pristine"; fi
  if nm "$SH46" | grep -q ' T sub_0040c059$'; then
    objcopy --redefine-sym sub_0040c059=sub_0040c059_partial "$SH46"
    echo "  objcopy $SH46: sub_0040c059 -> sub_0040c059_partial (jtswitch)"
  fi
fi

# (card t_a0cd461c) sub_004aed8b = o parser do .desc de nivel (chamado de
# 0x4af7bc, um por nivel): preenche o registro de 0xa4 (name/briefing/locid/
# music + o container de MODOS em +0x8c, dados em +0x90/+0x94) e 0x004b1570 e'
# o insert(container, &ModeEntry) que ele usa.  Chamados por vtable/call direto
# -> objcopy + wrappers que despejam os campos.  Knob: DESC=1|2.
SH63=/tmp/bfhobj4/shard_0063.o
if [ -f "$SH63" ]; then
  if [ ! -f "$SH63.pristine" ]; then cp -p "$SH63" "$SH63.pristine"; fi
  if nm "$SH63" | grep -q ' T sub_004aed8b$'; then
    objcopy --redefine-sym sub_004aed8b=sub_004aed8b_lifted "$SH63"
    echo "  objcopy $SH63: sub_004aed8b -> sub_004aed8b_lifted (level desc parser hook)"
  fi
fi
SH52=/tmp/bfhobj4/shard_0052.o
if [ -f "$SH52" ]; then
  if [ ! -f "$SH52.pristine" ]; then cp -p "$SH52" "$SH52.pristine"; fi
  if nm "$SH52" | grep -q ' T sub_004b1570$'; then
    objcopy --redefine-sym sub_004b1570=sub_004b1570_lifted "$SH52"
    echo "  objcopy $SH52: sub_004b1570 -> sub_004b1570_lifted (ModeEntry insert hook)"
  fi
fi

SH23=/tmp/bfhobj4/shard_0023.o
if [ -f "$SH23" ]; then
  if [ ! -f "$SH23.pristine" ]; then cp -p "$SH23" "$SH23.pristine"; fi
  if nm "$SH23" | grep -q ' T sub_0078464b$'; then
    objcopy --redefine-sym sub_0078464b=sub_0078464b_lifted "$SH23"
    echo "  objcopy $SH23: sub_0078464b -> sub_0078464b_lifted (TiXml ReadName fix)"
  fi
fi

SH45B=/tmp/bfhobj4/shard_0045.o
if [ -f "$SH45B" ]; then
  if [ ! -f "$SH45B.pristine" ]; then cp -p "$SH45B" "$SH45B.pristine"; fi
  if nm "$SH45B" | grep -q ' T sub_0085924a$'; then
    objcopy --redefine-sym sub_0085924a=sub_0085924a_lifted "$SH45B"
    echo "  objcopy $SH45B: sub_0085924a -> _stricmp hook"
  fi
fi

SH47=/tmp/bfhobj4/shard_0047.o
if [ -f "$SH47" ]; then
  if [ ! -f "$SH47.pristine" ]; then cp -p "$SH47" "$SH47.pristine"; fi
  if nm "$SH47" | grep -q ' T sub_006677bd$'; then
    objcopy --redefine-sym sub_006677bd=sub_006677bd_lifted "$SH47"
    echo "  objcopy $SH47: sub_006677bd -> sub_006677bd_lifted (desc file load hook)"
  fi
fi

SH35=/tmp/bfhobj4/shard_0035.o
if [ -f "$SH35" ]; then
  if [ ! -f "$SH35.pristine" ]; then cp -p "$SH35" "$SH35.pristine"; fi
  if nm "$SH35" | grep -q ' T sub_00785022$'; then
    objcopy --redefine-sym sub_00785022=sub_00785022_lifted "$SH35"
    echo "  objcopy $SH35: sub_00785022 -> sub_00785022_lifted (tixml parse hook)"
  fi
fi

# (card t_cd63d679) sub_0067b598 e' o laco de UI que trata o clique na linha da
# persona; o shard_0032 foi liftado sem JTSWITCH=1 e o switch em 0x67b608
# (`jmp dword [eax*4+0x67b978]`) virava DISPATCH_TAIL para alvos que nao sao
# bloco nem funcao -> `[missing] tail dispatch a 0x0067b65e` no caminho pos-CONN.
# sub_0067b598_full.c e' a mesma funcao com JTSWITCH=1 (83 blocos vs 8; diff
# aditivo, 0 blocos removidos).  Renomeia no .o para o corpo completo vencer.
SH32=/tmp/bfhobj4/shard_0032.o
if [ -f "$SH32" ]; then
  if [ ! -f "$SH32.pristine" ]; then cp -p "$SH32" "$SH32.pristine"; fi
  if nm "$SH32" | grep -q ' T sub_0067b598$'; then
    objcopy --redefine-sym sub_0067b598=sub_0067b598_partial "$SH32"
    echo "  objcopy $SH32: sub_0067b598 -> sub_0067b598_partial (jtswitch)"
  fi
fi

# (card t_b402c487) sub_00689ea5 e' o MagmaNewNucleusTokenResult: extrai o texto
# do no' <token> para this+0x2c e deixa o comprimento em this+0x40.
SH37=/tmp/bfhobj4/shard_0037.o
if [ -f "$SH37" ]; then
  if [ ! -f "$SH37.pristine" ]; then cp -p "$SH37" "$SH37.pristine"; fi
  if nm "$SH37" | grep -q ' T sub_00689ea5$'; then
    objcopy --redefine-sym sub_00689ea5=sub_00689ea5_lifted "$SH37"
    echo "  objcopy $SH37: sub_00689ea5 -> sub_00689ea5_lifted (magma token hook)"
  fi
fi

# (card t_b402c487) sub_0066758c copia o NOME DA RAIZ do documento TiXml para o
# wrapper (wrapper+4 = std::string, via ??4/assign).  Se essa copia falhar, a
# checagem "raiz == success" nunca passa (codigo 6003).
SH45=/tmp/bfhobj4/shard_0045.o
if [ -f "$SH45" ]; then
  if [ ! -f "$SH45.pristine" ]; then cp -p "$SH45" "$SH45.pristine"; fi
  if nm "$SH45" | grep -q ' T sub_0066758c$'; then
    objcopy --redefine-sym sub_0066758c=sub_0066758c_lifted "$SH45"
    echo "  objcopy $SH45: sub_0066758c -> sub_0066758c_lifted (root name hook)"
  fi
fi
# (card t_d00d60ba) cadeia de INIT do subsistema de rede do cliente: os quatro
# degraus sao chamados DIRETO (e8), entao o hook e' wrapper de simbolo.  O knob
# e' NETDBG=1 (OFF por padrao -- sem ele o wrapper so' repassa ao corpo liftado).
#   0x4b4e47 EABackend::init (chama 0x8b0f9c em 0x4b5441)
#   0x8b0f9c Net::init(driver)  -- exige driver == [0x11fc834]
#   0x8b473f getOrCreateDriver  -- grava [0x11fc834]
#   0x8c9eba getOrCreateTransport -- grava [0x11fcce0] (o singleton do send/recv)
SH53N=/tmp/bfhobj4/shard_0053.o
if [ -f "$SH53N" ]; then
  if nm "$SH53N" | grep -q ' T sub_004b4e47$'; then
    objcopy --redefine-sym sub_004b4e47=sub_004b4e47_lifted "$SH53N"
    echo "  objcopy $SH53N: sub_004b4e47 -> sub_004b4e47_lifted (EABackend init hook)"
  fi
fi
SH25N=/tmp/bfhobj4/shard_0025.o
if [ -f "$SH25N" ]; then
  if nm "$SH25N" | grep -q ' T sub_008b0f9c$'; then
    objcopy --redefine-sym sub_008b0f9c=sub_008b0f9c_lifted "$SH25N"
    echo "  objcopy $SH25N: sub_008b0f9c -> sub_008b0f9c_lifted (Net::init hook)"
  fi
fi
SH06N=/tmp/bfhobj4/shard_0006.o
if [ -f "$SH06N" ]; then
  if nm "$SH06N" | grep -q ' T sub_008b473f$'; then
    objcopy --redefine-sym sub_008b473f=sub_008b473f_lifted "$SH06N"
    echo "  objcopy $SH06N: sub_008b473f -> sub_008b473f_lifted (getOrCreateDriver hook)"
  fi
fi
# (card t_ae6813ae) 0x8492e9 classifica o datagrama NPP do connect (le 4 bits
# de classe + 8 de flags).  E' chamada DIRETA de 0x82bfa5, entao o unico jeito
# de ver a classe e' envolver o corpo.
SH50N=/tmp/bfhobj4/shard_0050.o
if [ -f "$SH50N" ]; then
  if nm "$SH50N" | grep -q ' T sub_008492e9$'; then
    objcopy --redefine-sym sub_008492e9=sub_008492e9_lifted "$SH50N"
    echo "  objcopy $SH50N: sub_008492e9 -> sub_008492e9_lifted (NPP class hook)"
  fi
fi
SH22N=/tmp/bfhobj4/shard_0022.o
if [ -f "$SH22N" ]; then
  if nm "$SH22N" | grep -q ' T sub_008c9eba$'; then
    objcopy --redefine-sym sub_008c9eba=sub_008c9eba_lifted "$SH22N"
    echo "  objcopy $SH22N: sub_008c9eba -> sub_008c9eba_lifted (getOrCreateTransport hook)"
  fi
fi

# (card t_47cfc895) Os oito alvos dos dois instrumentos de medida do card.
# t47_probe.c ocupa o nome ORIGINAL de cada um; o corpo liftado ganha o sufixo
# _lifted.  Como o rename e' no .o do shard, TODO call-site (o direto do lift e
# o ponteiro da fntab) passa pelo wrapper -- que e' pass-through puro quando o
# knob esta' OFF.
#   sub_008e1e69  handler FESL 'ECHO' que faz [GameClient+0x120]=1  (TIDPROBE)
#   sub_008adfff  epilogo SEH compartilhado, 16144 call-sites       (EPIRING)
#   sub_006999f6  destrutor que guarda `this` em esi                (DDTOR/CSGUARD)
#   os cinco callees diretos dele, para a guarda de ABI             (CSGUARD)
for spec in "0020:sub_008e1e69:ECHO handler" \
            "0061:sub_008adfff:EH epilogue" \
            "0021:sub_006999f6:destructor" \
            "0019:sub_006995c8:dtor callee" \
            "0062:sub_0081397d:dtor callee" \
            "0008:sub_0069ab81:dtor callee" \
            "0060:sub_0069a9c1:dtor callee" \
            "0059:sub_0069a970:container dtor" \
            "0014:sub_0085984e:string formatter" \
            "0062:sub_0040329c:R3 alloc callee" \
            "0044:sub_0059e69a:R3 callee" \
            "0039:sub_00687443:R3 callee" \
            "0030:sub_0078dda8:R3 message formatter" \
            "0037:sub_0078e3b8:R3 message builder" \
            "0057:sub_008adf27:R3 EH prolog" \
            "0058:sub_008adf5a:R3 EH prolog GS" \
            "0020:sub_004010d2:R3 operator<<(char*)" \
            "0046:sub_008b93d4:ServiceHub job pump (DRAINGUARD)" \
            "0029:sub_008b91e5:ServiceHub list dtor (LISTGUARD)" \
            "0051:sub_004b4c03:front end object dtor (QUITDTORSKIP)" \
            "0001:sub_008b99a1:ServiceHub dtor (SERVICEHUBSKIP)" \
            "0023:sub_00862aa6:_Tree::erase (TREEGUARD)" \
            "0001:sub_00860ccf:_Tree increment (TREEGUARD)" \
            "0048:sub_00860609:erase de container (ERASEPROBE)" \
            "0052:sub_00860797:manager registry dtor (MANAGERSKIP)" \
            "0005:sub_00414b22:_List::_Tidy do dtor 0x40ab4a (LISTGUARD2)"; do
  sh=/tmp/bfhobj4/shard_${spec%%:*}.o
  rest=${spec#*:}; sym=${rest%%:*}; why=${rest#*:}
  [ -f "$sh" ] || continue
  if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
  if nm "$sh" | grep -q " T $sym\$"; then
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted ($why probe)"
  fi
done

# vsemu.c (o interpretador de shader — vs_compile/ps_to_msl/vs_run) NÃO tem cópia
# nesta árvore: vem de nfsu2-web-src/runtime.  Sem ele o link deixava vs_compile
# indefinido e o call caía num slot .plt.sec ZERADO (rodada 15).
WEBRT=/root/bfh-work/nfsu2-web-src/runtime
# Cabeçalhos são globais (-I.): msvcp_args.h é a tabela de nargs dos imports
# MSVCP e um conserto nela NÃO pode ficar fora do binário só porque o .c que a
# inclui (win32.c) não mudou -- aconteceu no card t_a57c9794 (build dizia OK e
# o bug continuava).  Qualquer .h mais novo que o .o força recompilar.
NEWEST_H=""
for h in ./*.h; do [ -f "$h" ] || continue
  if [ -z "$NEWEST_H" ] || [ "$h" -nt "$NEWEST_H" ]; then NEWEST_H="$h"; fi
done
for s in $SRCS; do
  src="$s.c"
  [ -f "$src" ] || src="$WEBRT/$s.c"
  if [ ! -f "$RT/$s.o" ] || [ "$src" -nt "$RT/$s.o" ] || { [ -n "$NEWEST_H" ] && [ "$NEWEST_H" -nt "$RT/$s.o" ]; }; then
    echo "  cc $src"
    # -Werror=implicit-function-declaration: this runtime is compiled with -w and
    # linked with --unresolved-symbols=ignore-all, so a call to a function that
    # was never declared (a macro the file does not have, e.g. GS()/A() in
    # win32_ext.c or win32.c) silently becomes a call into a ZEROED .plt.sec
    # slot -> SIGSEGV at addr=(nil) far from the typo.  Twice measured; make it
    # a compile error instead.
    nice -n 19 gcc -O0 -w -Werror=implicit-function-declaration -I. -I/root/bfh-work/nfsu2-web-src/gen/all2 -c "$src" -o "$RT/$s.o"
  fi
done
# (card t_c722120a) fntab.c/impargs.c do gen/all2 sao as TABELAS GLOBAIS que
# dispatch_init consome (g_fn_addr/g_fn_ptr/g_fn_count e g_imp/g_imp_count,
# 129051 funcoes + 621 imports).  Antes eles ficavam so como .o velho em
# /tmp/bfhrt4; um build limpo NAO os recompilava, o link deixava os simbolos
# indefinidos (slot 0) e dispatch_init lia g_fn_addr[i]=0 -> SIGSEGV no boot.
GALL2=/root/bfh-work/nfsu2-web-src/gen/all2
for s in fntab impargs; do
  src="$GALL2/$s.c"
  [ -f "$src" ] || continue
  if [ ! -f "$RT/$s.o" ] || [ "$src" -nt "$RT/$s.o" ]; then
    echo "  cc $src"
    nice -n 19 gcc -O0 -w -Werror=implicit-function-declaration -I. -I"$GALL2" -c "$src" -o "$RT/$s.o"
  fi
done
# (card t_09a57850) Wrap sub_701bf22d (RendDX9 render-object walk) with a
# probe wrapper in pool_rdxwrap.c.  Rename the lifted body and let our
# wrapper call it.
if [ -f "$RDXOBJ/shard_0015.o" ]; then
  if [ ! -f "$RDXOBJ/shard_0015.o.pristine" ]; then cp -p "$RDXOBJ/shard_0015.o" "$RDXOBJ/shard_0015.o.pristine"; fi
  if nm "$RDXOBJ/shard_0015.o" | grep -q ' T sub_701bf22d$'; then
    objcopy --redefine-sym sub_701bf22d=sub_701bf22d_lifted "$RDXOBJ/shard_0015.o"
    echo "  objcopy $RDXOBJ/shard_0015.o: sub_701bf22d -> sub_701bf22d_lifted (rdxwrap probe)"
  fi
fi
# (card t_7dd7c259) sub_70004f93 = a descida de std::map<std::string,...> do
# RendDX9 (VA 0x10004f93 -> jmp 0x10041c99): congela em 0x70041cb3 quando o
# `cmp BYTE [esi+0x39],0` (_Isnil) nunca ve o no-sentinela.  Chama-se por
# `call sub_70004f93` de DENTRO do proprio shard_0013 (sub_70007a95, sub_700094a8)
# e de shard_0000, entao `objcopy --redefine-sym` NAO serve: ele renomeia tambem
# as REFERENCIAS do mesmo objeto e os call-sites intra-shard passariam por fora
# do wrapper (medido: o processo congelava dentro de sub_70004f93_lifted com o
# wrapper sem ver uma unica chamada).  A renomeacao e' feita so' na DEFINICAO do
# .c gerado (call-sites intactos -> resolvem para pool_mapwrap.c).
if [ -f /root/bfh-work/nfsu2-web-src/gen/rdx/shard_0013.c ]; then
  if grep -q '^void sub_70004f93(CPU \*restrict c) {' /root/bfh-work/nfsu2-web-src/gen/rdx/shard_0013.c; then
    echo "  !! shard_0013.c ainda define sub_70004f93 (rode a renomeacao da definicao)"
  fi
fi
# (card t_d4301fe5) pool_meshwrap.c probes for mesh->material->texture pipeline:
# sub_70191b2d (mesh file loader, shard_0005), sub_70212731 (renderable list iterate,
# shard_0002), sub_70191f41 (material builder, shard_0006).
for spec in "0005:sub_70191b2d" "0002:sub_70212731" "0006:sub_70191f41"; do
  shtmp="$RDXOBJ/shard_${spec%%:*}.o"
  sym="${spec#*:}"
  if [ -f "$shtmp" ]; then
    if [ ! -f "$shtmp.pristine" ]; then cp -p "$shtmp" "$shtmp.pristine"; fi
    if nm "$shtmp" | grep -q " T $sym\$"; then
      objcopy --redefine-sym "$sym=${sym}_lifted" "$shtmp"
      echo "  objcopy $shtmp: $sym -> ${sym}_lifted (meshwrap probe)"
    fi
  fi
done
# (card t_c722120a) pool_mapwrap.c ocupa sub_701f6c0b (shard_0011) e
# sub_701f6d98 (shard_0013) do RendDX9; o rename era manual em /tmp/rdxobj.
# Numa arvore limpa o link morre em "multiple definition" sem isto.
for pair in sub_701f6c0b:shard_0011 sub_701f6d98:shard_0013; do
  sym=${pair%%:*}; shn=${pair##*:}; sh="$RDXOBJ/$shn.o"
  if [ -f "$sh" ]; then
    if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
    if nm "$sh" | grep -q " T $sym\$"; then
      objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
      echo "  objcopy $sh: $sym -> ${sym}_lifted (mapwrap probe)"
    fi
  fi
done
# (card t_8d23372f) 0x80904d (busca no scope-stack do console) e 0x839d22
# (push/pop do escopo de script) sao chamados DIRETO pelo lift; dispatch_patch
# (fntab) NAO intercepta.  Mesmo tratamento do LINEDBG/0x80a45a: renomeia o
# corpo no shard e pool_local_probe.c passa a ocupar o simbolo (knob SCOPEWRAP).
SHWRAP1=/tmp/bfhobj4/shard_0060.o
if [ -f "$SHWRAP1" ] && nm "$SHWRAP1" | grep -q ' T sub_0080904d$'; then
  if [ ! -f "$SHWRAP1.pristine" ]; then cp -p "$SHWRAP1" "$SHWRAP1.pristine"; fi
  objcopy --redefine-sym sub_0080904d=sub_0080904d_lifted "$SHWRAP1"
  echo "  objcopy $SHWRAP1: sub_0080904d -> sub_0080904d_lifted (scope lookup hook)"
fi
SHWRAP2=/tmp/bfhobj4/shard_0059.o
if [ -f "$SHWRAP2" ] && nm "$SHWRAP2" | grep -q ' T sub_00839d22$'; then
  if [ ! -f "$SHWRAP2.pristine" ]; then cp -p "$SHWRAP2" "$SHWRAP2.pristine"; fi
  objcopy --redefine-sym sub_00839d22=sub_00839d22_lifted "$SHWRAP2"
  echo "  objcopy $SHWRAP2: sub_00839d22 -> sub_00839d22_lifted (scope push/pop hook)"
fi
# (card t_8d23372f) 0x485053 = handler do "Debug assertion failed!" (MessageBox
# + exit(42)).  Chamado DIRETO pelos asserts; renomeia para o wrapper do
# pool_local_probe.c poder pular (knob NOASSERT) e logar file/line.
SHA1=/tmp/bfhobj4/shard_0001.o
if [ -f "$SHA1" ] && nm "$SHA1" | grep -q ' T sub_00485053$'; then
  if [ ! -f "$SHA1.pristine" ]; then cp -p "$SHA1" "$SHA1.pristine"; fi
  objcopy --redefine-sym sub_00485053=sub_00485053_lifted "$SHA1"
  echo "  objcopy $SHA1: sub_00485053 -> sub_00485053_lifted (assert handler)"
fi
# (card t_66480621) ClientInterface: 0x66fe36 (ctor), 0x66ff61 (addClient),
# 0x66fc9f (refreshClients), 0x66fba4 (selectClient) e 0x670bdc (push_back) sao
# chamados DIRETO pelo lift -- dispatch_patch (g_dtab) NAO intercepta.  Renomeia
# o corpo no shard; pool_local_probe.c ocupa o simbolo (knob CICLI).
for sym in sub_0066fe36 sub_0066ff61 sub_0066fc9f sub_0066fba4 sub_00670bdc; do
  for sh in /tmp/bfhobj4/shard_*.o; do
    if nm "$sh" 2>/dev/null | grep -q " T $sym\$"; then
      if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
      objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
      echo "  objcopy $sh: $sym -> ${sym}_lifted (cicli hook)"
    fi
  done
done
# Clean up pristine restoration that can corrupt the build
[ -f "$RDXOBJ/shard_0005.o.pristine" ] && [ -f "$RDXOBJ/shard_0005.o" ] && true
# (card t_21e7315f) 0x401f58 (Backend::connect, call *0x28 = enter) e 0x402359
# (login+pump) sao alcancados por THUNKS (0x40108c jmp 0x401f58, 0x401091 jmp
# 0x402359) e o lifter INLINEIA esses jmp como label dentro do thunk — renomear
# o corpo (sub_00401f58) nao intercepta nada.  O ponto de interceptacao e o
# THUNK, chamado por simbolo (call rel32 -> chamada C direta).  Idem CRT:
# 0x8ae31b call 0x4010a5 (jmp 0x402744 = WinMain) -> 0x401041 (jmp 0x402626 =
# GameStartup).  pool_local_probe.c ocupa os 4 nomes; knob LOGINDBG.
for pair in sub_0040108c:shard_0012 sub_00401091:shard_0013 sub_00401041:shard_0005 sub_004010a5:shard_0014; do
  sym=${pair%%:*}; shn=${pair##*:}; sh=/tmp/bfhobj4/$shn.o
  if [ -f "$sh" ]; then
    if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
    if nm "$sh" | grep -q " T $sym\$"; then
      objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
      echo "  objcopy $sh: $sym -> ${sym}_lifted (login path hook)"
    fi
  fi
done
# (card t_f0fe5666) sub_00406eca = o FRAME do front end, chamado DIRETO em
# 0x410113/0x410275 (PUSH32(ret); sub_00406eca(c) no lift) -> dispatch_patch nao
# o ve.  O simbolo e' renomeado e pool_presstop.c conta presents/frame.
for sh in /tmp/bfhobj4/shard_0050.o; do
  if [ -f "$sh" ] && nm "$sh" | grep -q ' T sub_00406eca$'; then
    if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
    objcopy --redefine-sym sub_00406eca=sub_00406eca_lifted "$sh"
    echo "  objcopy $sh: sub_00406eca -> sub_00406eca_lifted (presstop frame hook)"
  fi
done
# (card t_7b321ef6) O servico de intervalos do AVM1 e' chamado DIRETO de dentro
# de movie::advance (PUSH32(ret); sub_7059887a(c) em two call sites) e o deref
# do iterador e' chamado DIRETO so' de dentro dele -> module_watch nao ve nada.
# Renomeia os 5 corpos no shard do SwiffPlayer; pool_swfnat.c ocupa os nomes.
# Knob: SWFIVX.
for pair in sub_7059887a:shard_0014 sub_705980bd:shard_0010 sub_70569008:shard_0006 \
            sub_70587526:shard_0008 sub_70587559:shard_0009; do
  sym=${pair%%:*}; shn=${pair##*:}; sh=$SWFOBJ/$shn.o
  if [ -f "$sh" ] && nm "$sh" | grep -q " T $sym\$"; then
    if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
    objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
    echo "  objcopy $sh: $sym -> ${sym}_lifted (avm1 timer hook)"
  fi
done
# (card t_49b00e8a) dar TELA VIVA ao front end pos-join.  Os dois caminhos que
# criam a tela do front end sao chamados DIRETO/indireto, entao o hook e' wrapper
# de simbolo:
#   0x4074b4 setScreen  (shard_0053)      -- cria em 0x40775a via vt+0x30
#   0x4195e0 handler de evento (shard_0031) -- (0xa,3) em 0x419824, (0xa,9) em 0x4196fb
# Knobs: SCRTRACE=1, SCREENNEW=1|2|3 (pool_screen_probe.c).
SHSC=/tmp/bfhobj4/shard_0053.o
if [ -f "$SHSC" ] && nm "$SHSC" | grep -q ' T sub_004074b4$'; then
  if [ ! -f "$SHSC.pristine" ]; then cp -p "$SHSC" "$SHSC.pristine"; fi
  objcopy --redefine-sym sub_004074b4=sub_004074b4_lifted "$SHSC"
  echo "  objcopy $SHSC: sub_004074b4 -> sub_004074b4_lifted (setScreen hook)"
fi
SHSQ=/tmp/bfhobj4/shard_0031.o
if [ -f "$SHSQ" ] && nm "$SHSQ" | grep -q ' T sub_004195e0$'; then
  if [ ! -f "$SHSQ.pristine" ]; then cp -p "$SHSQ" "$SHSQ.pristine"; fi
  objcopy --redefine-sym sub_004195e0=sub_004195e0_lifted "$SHSQ"
  echo "  objcopy $SHSQ: sub_004195e0 -> sub_004195e0_lifted (screen event hook)"
fi
# (card t_4dbe79ac) As duas caras do crash pos-join: 0x4886b5 (exe, chamado pelo
# laco do frame em 0x41008e) e 0x701f5f4f (RendDX9, onde o SIGSEGV cai no `ret`).
# pool_fparwatch.c fornece os simbolos e loga esp/ret na entrada (FPARWATCH=1).
SHSQ2=/tmp/bfhobj4/shard_0031.o
if [ -f "$SHSQ2" ] && nm "$SHSQ2" | grep -q ' T sub_004886b5$'; then
  if [ ! -f "$SHSQ2.pristine" ]; then cp -p "$SHSQ2" "$SHSQ2.pristine"; fi
  objcopy --redefine-sym sub_004886b5=sub_004886b5_lifted "$SHSQ2"
  echo "  objcopy $SHSQ2: sub_004886b5 -> sub_004886b5_lifted (fparwatch)"
fi
SHRDX3=$RDXOBJ/shard_0012.o
if [ -f "$SHRDX3" ] && nm "$SHRDX3" | grep -q ' T sub_701f5f4f$'; then
  if [ ! -f "$SHRDX3.pristine" ]; then cp -p "$SHRDX3" "$SHRDX3.pristine"; fi
  objcopy --redefine-sym sub_701f5f4f=sub_701f5f4f_lifted "$SHRDX3"
  echo "  objcopy $SHRDX3: sub_701f5f4f -> sub_701f5f4f_lifted (fparwatch)"
fi
# O Present do swap chain sai sempre de 0x7001e2fe (EndFrame do renddx9); para
# nomear o CHAMADOR (frame do front end x pump do join) o wrapper loga a pilha.
SHRDXE=$RDXOBJ/shard_0005.o
if [ -f "$SHRDXE" ] && nm "$SHRDXE" | grep -q ' T sub_70003738$'; then
  if [ ! -f "$SHRDXE.pristine" ]; then cp -p "$SHRDXE" "$SHRDXE.pristine"; fi
  objcopy --redefine-sym sub_70003738=sub_70003738_lifted "$SHRDXE"
  echo "  objcopy $SHRDXE: sub_70003738 -> sub_70003738_lifted (EndFrame caller hook)"
fi
SHREN=/tmp/bfhobj4/shard_0020.o
# (card t_5af57d9d) Camera::vt[0x18] (0x75163f) -> 0x750da2 -> 0x850ef1: quem
# monta a matriz de camera+0x11c.  Os tres corpos sao chamados direto (C call)
# dentro/entre shards, entao o instrumento e' renomear a definicao e deixar
# pool_camwrite_probe.c ocupar o simbolo.  Knob: CW=1.
# (card t_c722120a) Cada simbolo que pool_camwrite_probe.c ocupa tem a DEFINICAO
# renomeada no shard que a define.  Antes o indice do shard era chutado
# (sub_0075163f:shard_0062 etc) e um rebuild de uma arvore regenerada — em que
# um simbolo migra de shard — deixava a colisao passar; sub_70196825 tinha ficado
# FORA da lista e era renomeado a mao em /tmp/rdxobj/shard_0014.o (nao reproduzivel).
# Agora varre os dois diretorios de shard e renomeia onde o `T sym` estiver; e'
# idempotente (depois de renomeado o nm nao acha mais `T sym`).
for sym in sub_0075163f sub_00750da2 sub_00850ef1 sub_006b3c0b sub_00465d6f \
           sub_00758630 sub_007515a0 sub_007501fe sub_70125f2e sub_70192b63 \
           sub_70196825 sub_700c126f sub_70120737 sub_70120a39 sub_70195573 \
           sub_7020fab2; do
  for sh in /tmp/bfhobj4/shard_*.o "$RDXOBJ"/shard_*.o; do
    [ -f "$sh" ] || continue
    if nm "$sh" 2>/dev/null | grep -q " T $sym\$"; then
      if [ ! -f "$sh.pristine" ]; then cp -p "$sh" "$sh.pristine"; fi
      objcopy --redefine-sym "$sym=${sym}_lifted" "$sh"
      echo "  objcopy $sh: $sym -> ${sym}_lifted (camwrite hook)"
    fi
  done
done
if [ -f "$SHREN" ] && nm "$SHREN" | grep -q ' T sub_00472c98$'; then
  if [ ! -f "$SHREN.pristine" ]; then cp -p "$SHREN" "$SHREN.pristine"; fi
  objcopy --redefine-sym sub_00472c98=sub_00472c98_lifted "$SHREN"
  echo "  objcopy $SHREN: sub_00472c98 -> sub_00472c98_lifted (scene render replay hook)"
fi
SHRDX2=$RDXOBJ/shard_0015.o
if [ -f "$SHRDX2" ] && nm "$SHRDX2" | grep -q ' T sub_70006fb4$'; then
  if [ ! -f "$SHRDX2.pristine" ]; then cp -p "$SHRDX2" "$SHRDX2.pristine"; fi
  objcopy --redefine-sym sub_70006fb4=sub_70006fb4_lifted "$SHRDX2"
  echo "  objcopy $SHRDX2: sub_70006fb4 -> sub_70006fb4_lifted (scene-render caller hook)"
fi
# (card t_533e3a12) sub_70125f2e = o TICK de render do RendDX9 (o laco que
# percorre a lista de draw entries [scene+0x34c]+0x38 e chama o walker).  O
# unico caller e' 0x701269ec dentro de sub_701269c0 (shard_0000): `call` direto
# intra-DLL, invisivel para module_watch.  Renomeia a DEFINICAO no shard_0014 e
# pool_camwrite_probe.c ocupa o simbolo (knob TK), medindo a lista na entrada
# do tick -- antes de qualquer iteracao.
SHTICK=$RDXOBJ/shard_0014.o
if [ -f "$SHTICK" ] && nm "$SHTICK" | grep -q ' T sub_70125f2e$'; then
  if [ ! -f "$SHTICK.pristine" ]; then cp -p "$SHTICK" "$SHTICK.pristine"; fi
  objcopy --redefine-sym sub_70125f2e=sub_70125f2e_lifted "$SHTICK"
  echo "  objcopy $SHTICK: sub_70125f2e -> sub_70125f2e_lifted (tick hook)"
fi
# (card t_533e3a12) sub_70192b63 = CTOR do viewport (zera o vetor de draw
# entries em +0x3c/+0x40/+0x44).  Chamado de sub_70121e06 (shard_0008), entao
# o rename no shard_0003 pega.  pool_camwrite_probe.c arma mprot em obj+0x40
# (last) e o SIGSEGV nomeia quem empurra a entrada (knob VP).
SHVP=$RDXOBJ/shard_0003.o
if [ -f "$SHVP" ] && nm "$SHVP" | grep -q ' T sub_70192b63$'; then
  if [ ! -f "$SHVP.pristine" ]; then cp -p "$SHVP" "$SHVP.pristine"; fi
  objcopy --redefine-sym sub_70192b63=sub_70192b63_lifted "$SHVP"
  echo "  objcopy $SHVP: sub_70192b63 -> sub_70192b63_lifted (viewport ctor hook)"
fi
nice -n 19 gcc -O0 $OBJ/*.o $RT/*.o $RDXOBJ/*.o /tmp/rdxrt/rdx_fntab.o /tmp/rdxrt/rdx_impargs.o /tmp/rdxrt/rdx_modinfo.o $SWFOBJ/*.o $DPOBJ/*.o \
    -o "$OUT" -lm -lpthread -lcrypto -lssl -lz -lpcre2-8 -lEGL -lGLESv2 -lX11 -Wl,--unresolved-symbols=ignore-all
echo "built $OUT $(stat -c %s "$OUT") bytes"
# `ignore-all` transforma um símbolo que falta num call para um slot .plt.sec
# ZERADO (executa `add %al,(%rax)` até cair no próximo stub .plt.sec).  Foi
# assim que vsemu.c fora do build virou "SIGSEGV addr=0x22" em pthread_create.
# Este check nomeia os buracos a cada build; os de MÓDULO são .c desta árvore
# que ficaram fora do link e devem ser fechados.
./linkholes.sh "$OUT"
