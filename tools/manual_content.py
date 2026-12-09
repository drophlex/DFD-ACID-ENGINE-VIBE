# DFD ACID ENGINE · Vibe – the manual's content (English / Spanish). Built by tools/manual.py (python3 tools/manual.py tools/manual_content.py).
NAME = 'DFD-ACID-ENGINE'
COLOR = '#C1FF3A'
BG = '#0A0A0A'
SHOTS = 'docs/images'
REPO = 'https://github.com/drophlex/DFD-ACID-ENGINE-VIBE'
DON = 'https://www.paypal.com/donate/?business=drophlex%40gmail.com&currency_code=MXN'

def build(T, shot, table):
    k = lambda s: f'<span class="k">{s}</span>'
    P = []
    P.append(('cover', f'''
<div><h1 style="font-size:52pt">DFD ACID ENGINE</h1><div class="tag">{T('acid and dirty electro bass machine for VIBE FM', 'máquina de bajos acid y dirty electro para VIBE FM')}</div>
<div class="ed">{T('Vibe edition · manual', 'edición Vibe · manual')} · v1.2.5</div></div>
{shot('stage')}
<div class="credit"><b>DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB</b><br>Yucatán, México<br>
Instagram @polaris.sound.lab · YouTube PolarisSoundLab · {REPO}<br><br>
{T('Free and open source (GPL-3.0). If it makes your tracks better, a donation keeps the lab running.', 'Gratis y de código abierto (GPL-3.0). Si mejora tus tracks, un donativo mantiene vivo el laboratorio.')}<br><br>
<a class="donate" href="{DON}">♥ {T('DONATE', 'DONAR')} · PayPal drophlex@gmail.com</a></div>'''))
    P.append(('', f'''
<h2><span class="n">1</span>{T('What it is', 'Qué es')}</h2>
<p class="lead">{T('One squelching voice – acid saw or square, a wall of seven detuned saws, or fidget – and a 16-step sequencer that goes up to 64. The generator writes usable lines in 16 styles; the DIRTY LAB makes them filthy with one press.', 'Una voz que chilla – acid saw o square, un muro de siete saws desafinadas, o fidget – y un secuenciador de 16 pasos que llega a 64. El generador escribe líneas que sí se usan en 16 estilos; el DIRTY LAB las ensucia con un botón.')}</p>
<h3>{T('Install', 'Instalar')}</h3>
<ul><li><b>VIBE FM VST</b>: {T('drop', 'arrastra')} <code>dfd-acid-engine.zip</code> {T('onto the plug-in window.', 'a la ventana del plug-in.')}</li>
<li><b>{T('Browser', 'Navegador')}</b>: {T('drop', 'arrastra')} <code>dfd-acid-engine.wasm</code> {T('onto the device in the Playground.', 'sobre el aparato en el Playground.')}</li>
<li><b>VIBE Box / VIBE FM</b>: {T('from The Firmware Hub.', 'desde The Firmware Hub.')}</li></ul>
<h3>{T('First minute', 'El primer minuto')}</h3>
<ul><li>{k('PLAY')} – NIGHT SIGNAL {T('starts on the GEN page (K1).', 'arranca en la página GEN (K1).')}</li>
<li>{T('Turn', 'Gira')} {k('A')} {T('and', 'y')} {k('B')}: {T('cutoff and resonance – always, on every page.', 'cutoff y resonancia – siempre, en cada página.')}</li>
<li>{k('DATA')}: {T('the next line · ', 'la siguiente línea · ')}{k('ENTER')}: {T('a new one · encoder 1: the style.', 'una nueva · perilla 1: el estilo.')}</li>
<li>{T('Hold a key while it plays: the line transposes (C3 = as written).', 'Sostén una tecla mientras suena: la línea se transporta (C3 = como está escrita).')}</li>
<li>K4 DIRTY · {k('F5')} DIRTY! – {T('a dirty style, a dirty sound and a new line.', 'un estilo sucio, un sonido sucio y una línea nueva.')}</li></ul>
{shot('screen', T('The GEN page: the line as a piano roll, the style, the scale, the root, the variation.', 'La página GEN: la línea como piano roll, el estilo, la escala, la raíz, la variación.'))}
'''))
    P.append(('', f'''
<h2><span class="n">2</span>{T('The controls', 'Los controles')}</h2>
{table([T('Control', 'Control'), T('What it does', 'Qué hace')], [
 ['Pads', T('the 16 steps on view: tap on / off · SHIFT + tap: accent · on SEQ a tap selects, a second switches', 'los 16 pasos a la vista: toca on / off · SHIFT + toque: acento · en SEQ un toque elige, otro cambia')],
 [T('Keys', 'Teclas'), T('playing: transpose the line (C3 = as written) · stopped: play the voice · REC: write the selected step', 'sonando: transportan la línea · detenido: tocan la voz · REC: escriben el paso elegido')],
 ['A / B', T('cutoff / resonance · SHIFT: volume / tempo · on SEQ: A = step, B = its note (SHIFT: cutoff / resonance)', 'cutoff / resonancia · SHIFT: volumen / tempo · en SEQ: A = paso, B = su nota (SHIFT: cutoff / resonancia)')],
 ['DATA · ENTER', T('the next line (variation) · a new line (SEQ: the step on / off) · ENTER held: FOCUS', 'la siguiente línea · una nueva (SEQ: el paso on / off) · ENTER sostenido: FOCUS')],
 [T('Encoders 1–4', 'Perillas 1–4'), T('the four values shown · SHIFT: the second row', 'los cuatro valores · SHIFT: la segunda fila')],
 ['K1–K6', 'GEN · SOUND · VOICE · DIRTY · FX · SEQ'],
 ['PLAY / STOP', T('run and stop (the DAW leads when it plays) · SHIFT + STOP: transpose back to 0', 'arranca y detiene (el DAW manda cuando suena) · SHIFT + STOP: transporte a 0')],
 ['HOME · MENU · RETURN', T('what every control does · credits and donate · the GEN page', 'qué hace cada control · créditos y donativo · la página GEN')],
])}
{shot('screen-help', '', half=True)}{shot('screen-sound', '', half=True)}
<div class="cap">{T('HOME, and the SOUND page.', 'HOME, y la página SOUND.')}</div>
'''))
    P.append(('', f'''
<h2><span class="n">3</span>{T('The pages', 'Las páginas')}</h2>
{table([T('Page', 'Página'), T('Encoders (SHIFT)', 'Perillas (SHIFT)'), 'F1–F6'], [
 ['GEN', T('style, scale, root, variation (tempo, swing, A/B morph, humanize)', 'estilo, escala, raíz, variación (tempo, swing, morph A/B, humanizar)'), T('GEN · MUTATE · LOCK NOTES · LOCK RHYTHM · MAKE B · PRESET', 'GEN · MUTATE · LOCK N · LOCK R · MAKE B · PRESET')],
 ['SOUND', T('cutoff, resonance, env mod, decay (accent, slide, drive, overdrive)', 'cutoff, resonancia, env mod, decay (acento, slide, drive, overdrive)'), T('VOICE · SAW/SQ · SOUND < > (21) · QUALITY 1×/2×/4× · FILL (held)', 'VOICE · SAW/SQ · SOUND < > (21) · QUALITY · FILL (sostenido)')],
 ['VOICE', T('wave, pulse width, sub, noise (detune, VCA decay, drop time, tone)', 'onda, ancho de pulso, sub, ruido (detune, VCA, caída del pitch, tono)'), 'VOICE · OCT − · OCT + · MUTE · KEYS · MIDI'],
 ['DIRTY', T('filth, growl, vowel, pump (pitch drop, crush bits, crush mix, width)', 'filth, growl, vocal, pump (pitch drop, crush, ancho estéreo)'), T('PUMP · CRUSH · RING · STUTTER (held) · DIRTY! · DIRTY >', 'PUMP · CRUSH · RING · STUTTER (sostenido) · DIRTY! · DIRTY >')],
 ['FX', T('delay mix, feedback, time, reverb (mod mix, mod rate, input amount, volume)', 'delay, feedback, tiempo, reverb (mod, entrada, volumen)'), T('DELAY · REVERB · MOD (SHIFT: type) · DYN · COMP · INPUT', 'DELAY · REVERB · MOD (SHIFT: tipo) · DYN · COMP · INPUT')],
 ['SEQ', T('note, gate, velocity, ratchet (chance, condition, micro, length)', 'nota, gate, velocidad, ratchet (probabilidad, condición, micro, largo)'), T('ACCENT · SLIDE · TIE · A / B · PAGE · REST (SHIFT: clear)', 'ACCENT · SLIDE · TIE · A / B · PAGE · REST (SHIFT: borrar)')],
])}
{shot('screen-dirty_go', '', half=True)}{shot('screen-seq', '', half=True)}
<div class="cap">{T('DIRTY! and the SEQ page.', 'DIRTY! y la página SEQ.')}</div>
<h3>{T('Audio in (FX · F6 INPUT)', 'Entrada de audio (FX · F6 INPUT)')}</h3>
<p>{T('SIDECHAIN: your kick in IN 1 ducks the acid. SQUELCH: your voice or guitar plays through the acid filter, in time with the line. BOTH does both. INPUT AMOUNT (FX, SHIFT) sets how much.', 'SIDECHAIN: tu bombo en IN 1 agacha el acid. SQUELCH: tu voz o guitarra pasa por el filtro acid, a tiempo con la línea. BOTH hace las dos. INPUT AMOUNT (FX, SHIFT) dice cuánto.')}</p>
'''))
    P.append(('', f'''
<h2><span class="n">4</span>{T('Styles, MIDI, the DAW', 'Estilos, MIDI, el DAW')}</h2>
<p>{T('16 styles × 4 scales × 32 variations, plus 14 factory patterns: acid house, acid techno, filter house, big beat, rave, braindance, electro, hypnotic, dirty house, fidget, and the DIRTY LAB’s octave pump, zap bounce, grind 16ths, call & response, stab gate and drop ride. Each recreates a genre’s technique – its rhythm grid, note palette, accent and slide habits – never a riff.',
 '16 estilos × 4 escalas × 32 variaciones, más 14 patrones de fábrica. Cada uno recrea la técnica de un género – su rejilla rítmica, su paleta de notas, sus acentos y slides – nunca un riff.')}</p>
<p>{T('MIDI out: every note, sample-exact, slide as legato, CC 102 / 103 for slide and accent, and MIDI clock. CV / gate: 1 V/oct and gate. The DAW leads the tempo and the position when it plays. The Editor: 13 cards, every parameter automatable, GEN / MUTATE / DIRTY! buttons and the line as a curve. The stage: a big piano roll, the 16 styles, an XY pad for cutoff × resonance.',
 'MIDI out: cada nota, exacta al sample, slide como legato, CC 102 / 103 para slide y acento, y reloj MIDI. CV / gate: 1 V/oct y gate. El DAW manda el tempo y la posición cuando suena. El Editor: 13 tarjetas, todo automatizable. El stage: un piano roll grande, los 16 estilos, un pad XY para cutoff × resonancia.')}</p>
{shot('screen-fx', '', half=True)}{shot('screen-about', '', half=True)}
<div class="tip">{T('New in 1.2.4: a clean output – no more saturation on the whole mix, peaks held by a look-ahead limiter; IN 1 is never clipped. The grit stays in DRIVE, OVERDRIVE and the DIRTY LAB. ', 'Nuevo en 1.2.4: una salida limpia – ya no se satura toda la mezcla, un limitador con anticipación controla los picos; IN 1 ya no se recorta. La suciedad sigue en DRIVE, OVERDRIVE y el DIRTY LAB. ')}{T('New in 1.2.3: on the SEQ page, encoder A picks the step and encoder B sets its note, so the sequencer works without pads. ', 'Nuevo en 1.2.3: en la página SEQ, el encoder A elige el paso y el encoder B su nota, así el secuenciador funciona sin pads. ')}{T('New in 1.2: the sound. The acid filter keeps its scream when you drive it hard (the classic early-90s squelch); GROWL – a formant “talking” filter moved by the envelope – plus WIDTH and 11 new filthy electro sounds in the DIRTY LAB, all original. In 1.1: GEN is K1, DATA steps through the lines, ENTER writes a new one.', 'Nuevo en 1.2: el sonido. El filtro acid conserva su grito aunque lo satures (el squelch clásico de principios de los 90); GROWL – un filtro de formantes que “habla”, movido por la envolvente – más WIDTH y 11 sonidos electro sucios nuevos en el DIRTY LAB, todos originales. En 1.1: GEN es K1, DATA recorre las líneas, ENTER escribe una nueva.')}</div>
<p>{T('Built with the VIBE FM SDK (Apache-2.0, © Sven Trogus). All sound is synthesized; no samples, no artist’s or manufacturer’s material. Web, plug-in and FM-1: https://github.com/drophlex/DFD-ACID-ENGINE', 'Hecho con el VIBE FM SDK. Todo el sonido es sintetizado. Web, plug-in y FM-1: https://github.com/drophlex/DFD-ACID-ENGINE')}</p>
<p><a class="donate" href="{DON}">♥ {T('DONATE', 'DONAR')} · PayPal drophlex@gmail.com</a></p>
'''))
    return P
