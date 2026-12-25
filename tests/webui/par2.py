"""Makes the small par2-file for files of the tests: the list of the files and the checksums of their blocks.

The format is described in "Parity Volume Set Specification 2.0". The repair blocks themselves are not needed, NZBGet
only reads their number from the names of the other par2-files.
"""

import hashlib
import struct
import zlib


def packet(set_id, kind, body):
    checked = set_id + b'PAR 2.0\0' + kind.ljust(8, b'\0') + body
    return b'PAR2\0PKT' + struct.pack('<Q', 32 + len(checked)) + hashlib.md5(checked).digest() + checked


def index_file(files, block_size):
    """"files" is {name: content}."""
    entries = []
    for name, content in files.items():
        hash16k = hashlib.md5(content[:16384]).digest()
        length = struct.pack('<Q', len(content))
        file_id = hashlib.md5(hash16k + length + name.encode()).digest()
        blocks = [content[i:i + block_size].ljust(block_size, b'\0') for i in range(0, len(content), block_size)]
        checksums = b''.join(hashlib.md5(block).digest() + struct.pack('<I', zlib.crc32(block)) for block in blocks)
        padded_name = name.encode().ljust(-(-len(name.encode()) // 4) * 4, b'\0')
        entries.append((file_id, hashlib.md5(content).digest() + hash16k + length + padded_name, checksums))
    entries.sort(key=lambda entry: entry[0][::-1])  # the numbers are little-endian
    main = struct.pack('<QI', block_size, len(entries)) + b''.join(entry[0] for entry in entries)
    set_id = hashlib.md5(main).digest()
    result = packet(set_id, b'Main', main)
    for file_id, description, checksums in entries:
        result += packet(set_id, b'FileDesc', file_id + description)
        result += packet(set_id, b'IFSC', file_id + checksums)
    return result
