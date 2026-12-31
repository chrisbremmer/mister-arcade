"""Package 600 frames of actual core output, retaining the raw traces on failure."""
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import wave
import zlib


def chunk(tag, data):
    return (struct.pack('>I', len(data)) + tag + data +
            struct.pack('>I', zlib.crc32(tag + data)))


def png(raw, scale):
    # Each row uses filter 0, repeated nearest-neighbor for the preview.
    rows = bytearray()
    for start in range(0, len(raw), 960):
        row = b''.join(raw[j:j+3]*scale for j in range(start, start+960, 3))
        rows.extend((b'\0' + row)*scale)
    header = struct.pack('>IIBBBBB', 320*scale, 240*scale, 8, 2, 0, 0, 0)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) +
            chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


def package():
    video, sound = Path('video.rgb'), Path('sound.pcm')
    size = 320*240*3
    if video.stat().st_size != 600*size or sound.stat().st_size != 480504*4:
        raise ValueError('Incomplete capture')
    with video.open('rb') as source:
        for frame in (0, 58, 84, 118, 157, 225, 277, 326, 385, 446, 552):
            source.seek(size*frame)
            raw = source.read(size)
            Path(f'frame-{frame:03}.png').write_bytes(png(raw, 1))
            if frame == 0:
                Path('ember-vault.png').write_bytes(png(raw, 3))
    with wave.open('effects.wav', 'wb') as out:
        out.setparams((2, 2, 48000, 0, 'NONE', 'not compressed'))
        out.writeframes(sound.read_bytes())
    for file in (video, sound):
        digest = hashlib.sha256()
        with file.open('rb') as stream:
            for data in iter(lambda: stream.read(65536), b''):
                digest.update(data)
        print(file, digest.hexdigest())
    if shutil.which('ffmpeg'):
        encoders = subprocess.run(['ffmpeg', '-hide_banner', '-encoders'],
                                  capture_output=True, text=True)
        if encoders.returncode or not {'libx264', 'aac'} <= set(encoders.stdout.split()):
            print('Skipping optional video. FFmpeg needs libx264 and AAC.')
            return
        subprocess.run([
            'ffmpeg', '-nostdin', '-loglevel', 'error', '-n', '-f', 'rawvideo',
            '-pixel_format', 'rgb24', '-video_size', '320x240',
            '-framerate', '50000000/834208', '-i', str(video), '-i', 'effects.wav',
            '-vf', 'scale=960:720:flags=neighbor', '-pix_fmt', 'yuv420p',
            '-c:v', 'libx264', '-threads', '3', '-crf', '15', '-c:a', 'aac',
            '-movflags', '+faststart', 'ember-vault.mp4'
        ], check=True)


if __name__ == '__main__':
    package()
