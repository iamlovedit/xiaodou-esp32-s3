"""Convert a local voice prompt to headerless PCM16LE, keeping plosives at the edges."""
from array import array
from pathlib import Path
import sys
import wave

with wave.open(sys.argv[1], 'rb') as wav:
    assert (wav.getframerate(), wav.getsampwidth(), wav.getnchannels()) == (16000, 2, 1)
    pcm = array('h', wav.readframes(wav.getnframes()))
if sys.byteorder == 'big':
    pcm.byteswap()
speech = [i for i, v in enumerate(pcm) if abs(v) > 160]
if not speech:
    raise ValueError('Silent prompt')
pcm = pcm[max(0, speech[0]-800):speech[-1]+1600]
peak = max(map(abs, pcm))
samples = array('h', (round(s * 22000 / peak) for s in pcm))
if sys.byteorder == 'big':
    samples.byteswap()
Path(sys.argv[2]).write_bytes(samples.tobytes())
print(Path(sys.argv[2]).name, len(samples) / 16000, 's')
