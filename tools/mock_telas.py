#!/usr/bin/env python3
"""
mock_telas.py — gera PNGs ilustrativos das telas (OLED e página web) para o
README, reproduzindo o layout de desenhar() e da PAGINA do .ino com valores de
exemplo. Não é captura real: as fotos da montagem ficam em circuit_images/.

Uso: python tools/mock_telas.py   (gera docs/prints/oled.png e docs/prints/pagina_web.png)
"""
import os
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
SAIDA = os.path.join(AQUI, "..", "docs", "prints")

# Valores de exemplo (mesmos do teste test_json_completo)
PCT, NIVEL, MEDIA, BRUTO, ESC, CLA, RSSI, UP = 57.3, "Ambiente", 1763, 1770, 100, 3000, -61, 123456
IP = "192.168.0.42"


def fonte(tam, negrito=False):
    nomes = (["arialbd.ttf", "DejaVuSans-Bold.ttf"] if negrito else []) + ["arial.ttf", "DejaVuSans.ttf"]
    for n in nomes:
        try:
            return ImageFont.truetype(n, tam)
        except OSError:
            pass
    return ImageFont.load_default()


def fonte_mono(tam):
    for n in ("consola.ttf", "cour.ttf", "DejaVuSansMono.ttf"):
        try:
            return ImageFont.truetype(n, tam)
        except OSError:
            pass
    return ImageFont.load_default()


def oled():
    """Mesmo layout de desenhar(): título, nível, % grande, barra e IP (128x64)."""
    W, H = 128, 64
    img = Image.new("1", (W, H), 0)
    d = ImageDraw.Draw(img)
    # fonte bitmap 6 px de largura, como a fonte 5x7 do Adafruit GFX (setTextSize(1))
    f1 = ImageFont.load_default_imagefont() if hasattr(ImageFont, "load_default_imagefont") else ImageFont.load_default()
    f3 = fonte_mono(26)
    d.text((0, -1), "Luminosidade", font=f1, fill=1)
    d.text((80, -1), NIVEL, font=f1, fill=1)
    d.text((0, 12), f"{round(PCT):3d}%", font=f3, fill=1)
    d.rectangle([0, 40, 127, 48], outline=1)
    larg = round(PCT * 124 / 100)
    d.rectangle([2, 42, 2 + larg - 1, 46], fill=1)
    d.text((0, 53), IP, font=f1, fill=1)
    # ampliar (pixels nítidos) e colorir como OLED azul-branca, com moldura do módulo
    esc = 5
    tela = img.resize((W * esc, H * esc), Image.NEAREST).convert("L")
    cor = Image.new("RGB", tela.size, (225, 240, 255))
    fundo = Image.new("RGB", tela.size, (8, 10, 16))
    tela = Image.composite(cor, fundo, tela)
    m = 36
    placa = Image.new("RGB", (tela.width + 2 * m, tela.height + 2 * m), (20, 60, 120))
    ImageDraw.Draw(placa).rounded_rectangle([8, 8, placa.width - 9, placa.height - 9], 18, outline=(60, 110, 180), width=3)
    placa.paste(tela, (m, m))
    placa.save(os.path.join(SAIDA, "oled.png"))


def pagina():
    """Mockup do cartão da página web (mesmas cores e campos da PAGINA)."""
    W, H = 560, 590
    bg, card, txt, sub, luz = (15, 17, 21), (24, 27, 34), (232, 232, 232), (154, 160, 170), (255, 204, 51)
    img = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(img)
    x0, y0, x1 = 40, 32, W - 40
    d.rounded_rectangle([x0, y0, x1, H - 32], 20, fill=card)
    p = x0 + 28
    y = y0 + 26
    d.text((p, y), "Estação de Luminosidade Wi-Fi", font=fonte(19), fill=sub)
    y += 44
    fbig = fonte(72, True)
    v = f"{PCT:.1f}"
    d.text((p, y), v, font=fbig, fill=txt)
    w = d.textlength(v, font=fbig)
    d.text((p + w + 8, y + 36), "%", font=fonte(30), fill=sub)
    y += 92
    d.text((p, y), NIVEL, font=fonte(20, True), fill=luz)
    y += 40
    larg = x1 - 28 - p
    d.rounded_rectangle([p, y, p + larg, y + 16], 8, fill=(42, 46, 56))
    fim = p + int(larg * PCT / 100)
    for i in range(p, fim):  # gradiente da barra
        t = (i - p) / max(1, larg)
        c = tuple(int(a + (b - a) * t) for a, b in zip((102, 82, 0), luz))
        d.line([(i, y), (i, y + 16)], fill=c)
    y += 40
    s = UP // 1000
    linhas = [("Média (mV)", str(MEDIA)), ("Última amostra (mV)", str(BRUTO)),
              ("Calibração escuro / claro", f"{ESC} / {CLA}"), ("Sinal Wi-Fi", f"{RSSI} dBm"),
              ("Ligado há", f"{s // 3600}h {s % 3600 // 60}m {s % 60}s")]
    f = fonte(17)
    for k, val in linhas:
        d.text((p, y), k, font=f, fill=sub)
        d.text((x1 - 28, y), val, font=f, fill=txt, anchor="ra")
        y += 30
    y += 16
    bw = (larg - 16) // 3
    for i, b in enumerate(["Marcar escuro", "Marcar claro", "Padrão"]):
        bx = p + i * (bw + 8)
        d.rounded_rectangle([bx, y, bx + bw, y + 44], 10, fill=(42, 46, 56))
        d.text((bx + bw / 2, y + 22), b, font=fonte(15), fill=txt, anchor="mm")
    y += 62
    d.text((p, y), "http://luz.local", font=fonte(15), fill=sub)
    img.save(os.path.join(SAIDA, "pagina_web.png"))


if __name__ == "__main__":
    os.makedirs(SAIDA, exist_ok=True)
    oled()
    pagina()
    print("docs/prints/oled.png e docs/prints/pagina_web.png gerados")
