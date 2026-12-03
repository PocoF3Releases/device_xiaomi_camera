# SPDX-License-Identifier: Apache-2.0

from hashlib import sha256
from pathlib import Path
from struct import Struct

_STOCK_NAME = b'_Z16getANativeWindowP7_JNIEnvP8_jobject'
_SHIM_NAME = b'miui_camera_connect_output_surface'
_STOCK_TEXT = '0fba3ee92338f5d70aa5f689a5c373dbcdb8ab174e0b062086fd598f8cbd8a24'
_OLD_PORT_TEXT = 'd3920f16c9a80243464a123dcab4800c403e5cd6a642c668af401a266e6f715e'
_ELF_HEADER = Struct('<16sHHIQQQIHHHHHH')
_SECTION = Struct('<IIQQQQIIQQ')
_SYMBOL = Struct('<IBBHQQ')
_RELA = Struct('<QQq')
_JUMP_SLOT = 1026


def fixup_camera_surface(_ctx, _file, file_path, *_args, **_kwargs):
    """Resolve both stock JNI session calls from the camera shim's definition."""
    path = Path(file_path)
    data = bytearray(path.read_bytes())
    ident, object_type, machine, _, _, _, shoff, _, _, _, _, sh_size, sh_count, sh_names = (
        _ELF_HEADER.unpack_from(data)
    )
    if ident[:7] != b'\x7fELF\x02\x01\x01' or (object_type, machine) != (3, 183):
        raise ValueError('Expected the Alioth AArch64 camera shared library')
    if sh_size != _SECTION.size or sh_names >= sh_count:
        raise ValueError('Unsupported camera section table')

    sections = [_SECTION.unpack_from(data, shoff + i * sh_size) for i in range(sh_count)]
    names_offset, names_size = sections[sh_names][4:6]
    names = data[names_offset : names_offset + names_size]
    by_name = {bytes(names[s[0] : names.index(0, s[0])]): s for s in sections}
    text = by_name[b'.text']
    text_offset, text_size = text[4:6]
    digest = sha256(data[text_offset : text_offset + text_size]).hexdigest()
    if digest not in (_STOCK_TEXT, _OLD_PORT_TEXT):
        raise ValueError('Unsupported Alioth camera algorithm code')

    dynsym = by_name[b'.dynsym']
    dynstr = sections[dynsym[6]]
    dynsym_offset, dynsym_size = dynsym[4:6]
    strings_offset, strings_size = dynstr[4:6]
    strings = data[strings_offset : strings_offset + strings_size]
    if dynsym[9] != _SYMBOL.size:
        raise ValueError('Unsupported camera dynamic symbol table')

    matches = []
    symbol_name_offsets = set()
    for index, offset in enumerate(range(dynsym_offset, dynsym_offset + dynsym_size, _SYMBOL.size)):
        entry = _SYMBOL.unpack_from(data, offset)
        name_offset = entry[0]
        symbol_name_offsets.add(name_offset)
        name = bytes(strings[name_offset : strings.index(0, name_offset)])
        if name in (_STOCK_NAME, _SHIM_NAME):
            matches.append((index, offset, entry, name))
    if len(matches) != 1:
        raise ValueError('Expected one camera surface helper')

    index, offset, (name_offset, info, other, shndx, value, size), name = matches[0]
    rela = by_name[b'.rela.plt']
    rela_offset, rela_size = rela[4:6]
    if (
        rela[6] != sections.index(dynsym)
        or rela[9] != _RELA.size
        or sum(
            _RELA.unpack_from(data, pos)[1] == ((index << 32) | _JUMP_SLOT)
            for pos in range(rela_offset, rela_offset + rela_size, _RELA.size)
        ) != 1
    ):
        raise ValueError('Camera surface helper must be reached through its PLT import')
    if name == _SHIM_NAME and (info, other, shndx, value, size) == (0x12, 0, 0, 0, 0):
        if digest != _STOCK_TEXT:
            raise ValueError('Unexpected camera instruction patch on the bridged library')
        return
    expected = (0x12, 0, sections.index(text), 0x8020, 760)
    if name != _STOCK_NAME or (info, other, shndx, value, size) != expected:
        raise ValueError('Unexpected camera surface helper definition')

    end = name_offset + len(_STOCK_NAME)
    if any(name_offset < other_offset < end for other_offset in symbol_name_offsets):
        raise ValueError('Camera helper shares a dynamic string with another symbol')

    # Keep both call sites and the PLT relocation. The undefined, renamed
    # entry cannot match as a definition in this ELF. The shim exports it.
    start = strings_offset + name_offset
    data[start : start + len(_STOCK_NAME)] = _SHIM_NAME.ljust(len(_STOCK_NAME), b'\0')
    _SYMBOL.pack_into(data, offset, name_offset, info, other, 0, 0, 0)

    if digest == _OLD_PORT_TEXT:
        # Drop the old vtable-slot edit in an already extracted library.
        data[text_offset + 0x26c : text_offset + 0x270] = bytes.fromhex('08 AD 40 F9')
    path.write_bytes(data)
