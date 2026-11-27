# t_905fd3d8 — o quadro preto não é alvo errado nem composite faltando. Nada rasteriza.

Medido com três sondas novas: RTDUMP (conteúdo do back buffer e de cada alvo), DRAWLOG (cada draw e op de alvo/clear em ordem) e GUESTBT (cadeia de retorno do guest).
