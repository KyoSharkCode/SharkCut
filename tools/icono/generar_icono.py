#!/usr/bin/env python3
"""Genera el icono de SharkCut (src/app/icons/sharkcut.svg, .png y .ico, y web/icono.png).

La aleta dorsal (curva delantera, punta hacia atrás y borde trasero cóncavo) en Bioluz,
asomando entre olas, sobre un cuadro redondeado azul abisal con borde Aleta (colores de
la marca, ver src/app/qml/Theme.qml). Es el mismo dibujo que LogoAleta.qml en la app. El
.ico lleva los tamaños de Windows (16 a 256 px).

Uso: python3 tools/icono/generar_icono.py   (necesita Pillow)
"""

import pathlib

from PIL import Image, ImageChops, ImageDraw

RAIZ = pathlib.Path(__file__).resolve().parents[2]
DESTINO = RAIZ / "src" / "app" / "icons"
WEB = RAIZ / "web"

ABISAL = "#0A1030"
ALETA = "#3A7BD5"
BIOLUZ = "#6FE3F0"

# La aleta (lienzo de 256 × 256): delantera de (50, 190) a la punta (204, 62) y trasera de
# vuelta a la base en (184, 190).
DELANTERA = ((50, 190), (92, 180), (150, 136), (204, 62))
TRASERA = ((204, 62), (180, 100), (168, 146), (184, 190))
# Las olas: seis medias ondas de 30 px desde (38, 186), 11 px de alto, trazo de 13.
OLA_X, OLA_Y, OLA_PASO, OLA_ALTO, OLA_TRAZO = 38, 186, 30, 11, 13

SVG = """<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">
  <defs><clipPath id="dentro"><rect x="13" y="13" width="230" height="230" rx="51"/></clipPath></defs>
  <rect x="8" y="8" width="240" height="240" rx="56" fill="#0A1030" stroke="#3A7BD5" stroke-width="10"/>
  <path d="M50 190 C92 180 150 136 204 62 C180 100 168 146 184 190 Z" fill="#6FE3F0"/>
  <path d="M38 186 q 15 -11 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 L218 250 L38 250 Z"
        fill="#0A1030" clip-path="url(#dentro)"/>
  <path d="M38 186 q 15 -11 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0" fill="none"
        stroke="#6FE3F0" stroke-width="13" stroke-linecap="round" stroke-linejoin="round"/>
</svg>
"""


def bezier(p0, p1, p2, p3, pasos=64):
    """Puntos de una curva cúbica."""
    puntos = []
    for i in range(pasos + 1):
        t = i / pasos
        u = 1 - t
        puntos.append(tuple(u**3 * a + 3 * u * u * t * b + 3 * u * t * t * c + t**3 * d
                            for a, b, c, d in zip(p0, p1, p2, p3)))
    return puntos


def ola(pasos=60):
    """Puntos de las olas: medias ondas alternas (q y t de la ruta SVG), como cuadráticas."""
    puntos = []
    for n in range(6):
        x0 = OLA_X + n * OLA_PASO
        alto = -OLA_ALTO if n % 2 == 0 else OLA_ALTO
        for i in range(pasos + 1):
            t = i / pasos
            # Cuadrática de (x0, y) a (x0 + paso, y) con el control a media altura × 2.
            x = x0 + OLA_PASO * t
            y = OLA_Y + 2 * (1 - t) * t * alto
            puntos.append((x, y))
    return puntos


def dibujar(lado=1024):
    """El icono a `lado` px (se dibuja grande y se reduce: bordes suaves)."""
    k = lado / 256
    imagen = Image.new("RGBA", (lado, lado), (0, 0, 0, 0))
    d = ImageDraw.Draw(imagen)
    d.rounded_rectangle([8 * k, 8 * k, 248 * k, 248 * k], radius=56 * k, fill=ABISAL,
                        outline=ALETA, width=round(10 * k))
    # La aleta, solo por encima de las olas (lo de debajo queda tapado por el agua).
    aleta = Image.new("L", (lado, lado), 0)
    contorno = bezier(*DELANTERA, 600) + bezier(*TRASERA, 600)
    ImageDraw.Draw(aleta).polygon([(x * k, y * k) for x, y in contorno], fill=255)
    agua = Image.new("L", (lado, lado), 255)
    puntos = ola()
    ImageDraw.Draw(agua).polygon([(x * k, y * k) for x, y in puntos] +
                                 [(puntos[-1][0] * k, 256 * k), (puntos[0][0] * k, 256 * k)],
                                 fill=0)
    visible = ImageChops.multiply(aleta, agua)
    imagen.paste(Image.new("RGBA", (lado, lado), BIOLUZ), (0, 0), visible)
    # Las olas: un círculo en cada punto (trazo de grosor uniforme y extremos redondos).
    radio = OLA_TRAZO / 2 * k
    for x, y in puntos:
        d.ellipse([x * k - radio, y * k - radio, x * k + radio, y * k + radio], fill=BIOLUZ)
    return imagen.resize((256, 256), Image.LANCZOS)


def main():
    DESTINO.mkdir(parents=True, exist_ok=True)
    (DESTINO / "sharkcut.svg").write_text(SVG, encoding="utf-8")
    imagen = dibujar()
    imagen.save(DESTINO / "sharkcut.png")
    imagen.save(WEB / "icono.png")
    imagen.save(DESTINO / "sharkcut.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
    print(DESTINO / "sharkcut.ico")


if __name__ == "__main__":
    main()
