"""Assemble a deterministic, local-only MiSTer build from the pinned export."""
from io import BytesIO
from pathlib import Path
import sys
import tarfile

import art

MODULES = ('vault_raster', 'vault_audio', 'vault_game', 'vault_video',
           'vault_core', 'emu')


def overlay(directory, mode):
    cpu = mode in ('cpu', 'arena')
    if mode == 'arena':
        import trial
        trial.generate(directory / 'rom')
    else:
        art.generate(directory / 'rom')
    files = {f'rtl/{name}.sv': Path(f'rtl/{name}.sv').read_bytes()
             for name in MODULES}
    qip = ''.join(f'set_global_assignment -name SYSTEMVERILOG_FILE {name}\n'
                  for name in files)
    if cpu:
        qip = qip.replace('rtl/vault_game.sv', 'rtl/vault_soc.sv')
        del files['rtl/vault_game.sv']
        for name in ('rtl/vault_soc.sv', 'rtl/vault_loader.sv'):
            files[name] = Path(name).read_bytes()
        files['rtl/picorv32.v'] = Path('build/pico/picorv32.v').read_bytes()
        files['rtl/COPYING'] = Path('build/pico/COPYING').read_bytes()
        qip += ('set_global_assignment -name VERILOG_MACRO "VAULT_M2=1"\n'
                'set_global_assignment -name SYSTEMVERILOG_FILE rtl/vault_loader.sv\n'
                'set_global_assignment -name VERILOG_FILE rtl/picorv32.v\n')
    files['files.qip'] = (qip + 'set_global_assignment -name SDC_FILE Template.sdc\n').encode()
    # sys/pll_q17.qip references this project-owned clock entry point.
    files['rtl/pll.qip'] = (b'set_global_assignment -name SYSTEMVERILOG_FILE '
                            b'[file join $::quartus(qip_path) vault_clock.sv]\n')
    files['rtl/vault_clock.sv'] = Path('rtl/vault_clock.sv').read_bytes()
    for rom in sorted((directory / 'rom').glob('*.hex')):
        files[rom.name] = rom.read_bytes()
    with tarfile.open(directory / 'upstream.tar') as project, \
            tarfile.open(directory / 'source.tar', 'x', format=tarfile.GNU_FORMAT) as output:
        for member in project:
            name = member.name
            if name.startswith('rtl/') or name in ('Template.sv', 'files.qip'):
                continue
            if member.isfile():
                files[name] = project.extractfile(member).read()
        for name, data in sorted(files.items()):
            member = tarfile.TarInfo(name)
            member.size = len(data)
            output.addfile(member, BytesIO(data))


if __name__ == '__main__':
    overlay(Path(sys.argv[1]), sys.argv[2])
