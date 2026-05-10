import numpy as np
import librosa
from pydub import AudioSegment

def to_pcm(pcm_file, mp3_file):
    y, sr = librosa.load(mp3_file, sr=44100, mono=True)
    pcm_data = (y * 32767).astype(np.int16)
    pcm_data.tofile(pcm_file)
    
def to_mp3(pcm_file):
    pcm_data = np.fromfile(pcm_file, dtype=np.int16)
    audio = AudioSegment(
        data=pcm_data.tobytes(),
        sample_width=2,      # 2 байта = 16 бит
        frame_rate=44100,    # частота дискретизации
        channels=1           # моно
    )
    audio.export("Smeshariki2.mp3", format="mp3", bitrate="192k")


# to_pcm("mp3.pcm", "Smeshariki.mp3")
to_mp3("txdata.pcm")