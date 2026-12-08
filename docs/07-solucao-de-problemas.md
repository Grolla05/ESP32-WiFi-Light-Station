# 07 — Solução de problemas

**Tabela 1 — Sintoma → causa → solução**

| Sintoma | Causa provável | Solução |
| --- | --- | --- |
| OLED fica apagada | Fios SDA/SCL trocados, VCC/GND invertidos ou endereço `0x3D` | Confira GPIO21 = SDA e GPIO22 = SCL; troque `OLED_ENDERECO` para `0x3D`. A página continua funcionando sem a OLED. |
| OLED mostra "conectando Wi-Fi..." para sempre | `secrets.h` errado ou rede 5 GHz | Corrija SSID/senha; use rede 2,4 GHz. A estação tenta de novo a cada 10 s. |
| `luz.local` não abre | Celular Android antigo sem mDNS, ou rede de visitante isolando dispositivos | Use o IP mostrado na OLED; confira se o celular está na mesma rede. |
| Porcentagem fica sempre em 0 % | LDR no pino errado, fio solto ou ligado num pino do ADC2 | Confira o jumper no **GPIO34** e o 3V3 no LDR. Veja `bruto_mv` no JSON. |
| Porcentagem fica sempre em 100 % | Divisor invertido (10 kΩ no 3V3 e LDR no GND) ou calibração estranha | Monte como no esquemático, ou recalibre (a conta aceita divisor invertido). Clique em **Padrão**. |
| Valor oscila muito | Ruído do Wi-Fi ou fio longo | Adicione C1 100 nF; encurte o fio do GPIO34. Aumente `JANELA_MEDIA`. |
| "Não salvei: os pontos ... 100 mV" | Escuro e claro marcados com pouca diferença de luz | Cubra bem o sensor para o escuro e use luz forte para o claro. |
| Calibração some ao reiniciar | Flash apagada ao gravar com "Erase All Flash" | Normal: calibre de novo, ou desative essa opção no IDE. |
| Upload falha em "Connecting..." | ESP32 não entrou em modo de gravação | Segure **BOOT** durante o início do upload; use cabo USB com dados. |
| CI falha em "Compilar firmware" | Biblioteca nova sem entrada no `sketch.yaml` | Adicione com o nome exato do Library Manager e versão. |
