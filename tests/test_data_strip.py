"""Mutations of per-object data stripping and binding checks; skipped until reconstruct.py has run."""
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tests'))
import elf_fixture
from audit import load_target
from data_strip import (SHN_ABS, ZERO_SYMBOL, chunk_alignments, load_zero_fills, offset_map, rtti_base_lists,
                        section_chunks, strip_objects, zero_fill_fingerprint)
from formats import Elf32
from project_build import check_pool, covered_functions, validate_object, validate_units
from setup import CONFIG


def relocation_targets(elf, section_name):
    """Names of the symbols that relocations located in a section refer to."""
    symbols = list(elf.symbols())
    index = next(s["index"] for s in elf.sections if s["name"] == section_name)
    for rela in elf.sections:
        if rela["type"] == 4 and rela["info"] == index:
            for offset in range(0, rela["size"], 12):
                _, info, _ = struct.unpack_from(">IIi", elf.contents(rela), offset)
                yield symbols[info >> 8]


class DataStripping(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = ROOT / 'build/reconstruction'
        if not (cls.build / 'units/Pad/compiled.o').exists():
            raise unittest.SkipTest('Run reconstruct.py first')
        cls.original_path, cls.original = load_target()
        cls.unit = json.loads((CONFIG / 'Pad.json').read_text())
        cls.compiled = (cls.build / 'units/Pad/compiled.o').read_bytes()

    def mutated(self, section_name, objects):
        unit = json.loads(json.dumps(self.unit))
        next(s for s in unit['sections'] if s['name'] == section_name)['stripped_objects'] = objects
        return unit

    def test_stripped_objects_move_after_the_kept_slice(self):
        obj = Elf32(strip_objects(self.compiled, self.unit))
        section = next(s for s in obj.sections if s['name'] == '.sbss')
        manifest = next(s for s in self.unit['sections'] if s['name'] == '.sbss')
        for symbol in obj.symbols():
            if symbol['section'] == section['index'] and symbol['type'] == 1:
                stripped = symbol['name'].split('$')[0] in manifest['stripped_objects']
                self.assertEqual(symbol['address'] >= manifest['size'], stripped, symbol['name'])
        self.assertEqual(len(obj.data), len(self.compiled))

    def test_dead_data_no_longer_keeps_a_discarded_function(self):
        before = {s['name'] for s in relocation_targets(Elf32(self.compiled), '.data')}
        after = {s['name'] for s in relocation_targets(Elf32(strip_objects(self.compiled, self.unit)), '.data')}
        self.assertIn('OnReset', before)
        self.assertNotIn('OnReset', after)

    def test_stripping_a_referenced_object_fails(self):
        sbss = next(s for s in self.unit['sections'] if s['name'] == '.sbss')
        unit = self.mutated('.sbss', sbss['stripped_objects'] + ['EnabledBits'])
        with self.assertRaisesRegex(ValueError, 'Retained code or data references trimmed data'):
            validate_object(Elf32(strip_objects(self.compiled, unit)), unit)

    def test_stripping_an_object_present_in_the_target_fails(self):
        unit = self.mutated('.sbss', ['__PADSpec'])
        with self.assertRaisesRegex(ValueError, 'Cannot strip an object present in the target'):
            validate_units(self.original, [unit])

    def test_a_weak_duplicate_may_be_stripped_from_inside_a_section(self):
        unit = self.mutated('.sbss', ['__PADSpec'])
        unit['weak_duplicates'] = ['__PADSpec']
        try:
            validate_units(self.original, [unit])
        except ValueError as error:
            self.assertNotIn('Cannot strip an object present in the target', str(error))

    def test_a_file_duplicate_may_be_stripped_from_inside_a_section(self):
        # A table that another unit of the same file places, compiled between a unit's own .data objects, is a
        # stripped file duplicate. No unit has one now (AIFilter.cpp's fragments had), so the case is made from the
        # whole AIFilter unit: its .data ends before its last two tables, as if another unit placed them.
        unit = json.loads((CONFIG / 'AIFilter.json').read_text())
        validate_units(self.original, [unit])
        tables = {'__vt__15CAIFilterObject': 0x80183800, '__vt__24MechanicCollisionChecker': 0x80183830}
        data = next(s for s in unit['sections'] if s['name'] == '.data')
        data['size'] = 0x80183800 - int(data['address'], 16)
        data['stripped_objects'] += tables
        unit['externals'].update({name: hex(address) for name, address in tables.items()})
        unit['file_duplicates'] = list(tables)
        validate_units(self.original, [unit])
        unit['file_duplicates'].remove('__vt__15CAIFilterObject')
        with self.assertRaisesRegex(ValueError, 'Cannot strip an object present in the target'):
            validate_units(self.original, [unit])

    def test_a_file_duplicate_function_may_have_no_placed_original(self):
        # Decision (ch): a unit may compile a real function it does not place (a draft body, stripped as a file
        # duplicate) only to get its file's table/.data order; the original copy then stays unmatched. Nothing asks
        # another unit to place that copy: AIObject's ~CAIObject copy validates with AIObject_ctor (its placer) gone,
        # its references go to the original address, and it earns no credit.
        units = [json.loads((CONFIG / name).read_text())
                 for name in json.loads((CONFIG / 'project.json').read_text())['units']]
        unit = next(u for u in units if u['id'] == 'AIObject')
        name = '__dt__9CAIObjectFv'
        self.assertIn(name, unit['file_duplicates'])
        address = int(unit['externals'][name], 16)
        others = [u for u in units if u['id'] != 'AIObject_ctor']
        self.assertFalse([u['id'] for u in others for f in covered_functions(u) if f[1] <= address < f[1] + f[2]])
        validate_units(self.original, [unit])
        self.assertNotIn(name, {f[0] for f in covered_functions(unit)})
        path = self.build / 'units/AIObject/compiled.o'
        if path.exists():
            after = Elf32(strip_objects(path.read_bytes(), unit))
            self.assertEqual([s['section'] for s in after.symbols() if s['name'] == name], [0])

    def test_a_duplicate_rtti_record_takes_its_base_list(self):
        path = self.build / 'units/debug_prof/compiled.o'
        if not path.exists():
            self.skipTest('debug_prof not built')
        obj = Elf32(path.read_bytes())
        lists = rtti_base_lists(obj, {'__RTTI__10CRenderBin'})
        self.assertEqual(len(lists), 1)
        self.assertTrue(next(iter(lists)).startswith('@'))
        self.assertEqual(rtti_base_lists(obj, {'__RTTI__14CRenderBinData'}), set())

    def test_weak_binding_is_checked_before_linking(self):
        compiled = (self.build / 'units/ctype/compiled.o').read_bytes()
        unit = json.loads((CONFIG / 'ctype.json').read_text())
        self.assertEqual(unit['functions'][0]['binding'], 2)
        validate_object(Elf32(strip_objects(compiled, unit)), unit)
        unit['functions'][0]['binding'] = 1
        with self.assertRaisesRegex(ValueError, 'Compiled function binding differs'):
            validate_object(Elf32(strip_objects(compiled, unit)), unit)

    def test_input_alignment_relaxes_only_the_section_header(self):
        # compartment_initclass (merged into compartment.cpp) had the only .sbss at 4 mod 8: its manifest and a
        # hand-built object of its layout keep these cases running.
        unit, description = elf_fixture.load('compartment_initclass')
        compiled = elf_fixture.build(description)
        sbss = next(s for s in unit['sections'] if s['name'] == '.sbss')
        self.assertEqual((int(sbss['address'], 16) % 8, sbss['input_alignment']), (4, 4))
        # Stripping with and without the input alignment differs only in the .sbss header.
        plain = json.loads(json.dumps(unit))
        del next(s for s in plain['sections'] if s['name'] == '.sbss')['input_alignment']
        before, after = Elf32(strip_objects(compiled, plain)), Elf32(strip_objects(compiled, unit))
        for old, new in zip(before.sections, after.sections):
            expected = 4 if old['name'] == '.sbss' else old['alignment']
            self.assertEqual((old['alignment'], new['alignment']), (old['alignment'], expected), old['name'])
            self.assertEqual(dict(old, alignment=0), dict(new, alignment=0))

    def test_input_alignment_needs_a_4_mod_8_placement(self):
        unit, _ = elf_fixture.load('compartment_initclass')
        validate_units(self.original, [unit])
        mutated = json.loads(json.dumps(unit))
        next(s for s in mutated['sections'] if s['name'] == '.text')['input_alignment'] = 4
        with self.assertRaisesRegex(ValueError, 'Input alignment is not needed'):
            validate_units(self.original, [mutated])
        pad = json.loads(json.dumps(self.unit))
        aligned = next(s for s in pad['sections'] if s['name'] == '.sbss' and int(s['address'], 16) % 8 == 0)
        aligned['input_alignment'] = 4
        with self.assertRaisesRegex(ValueError, 'Input alignment is not needed'):
            validate_units(self.original, [pad])

    def test_input_alignment_only_relaxes_data(self):
        # compartment_initclass (merged into compartment.cpp) had the only .sbss at 4 mod 8: its manifest and a
        # hand-built object of its layout keep these cases running.
        unit, description = elf_fixture.load('compartment_initclass')
        compiled = elf_fixture.build(description)
        next(s for s in unit['sections'] if s['name'] == '.text')['input_alignment'] = 4
        with self.assertRaisesRegex(ValueError, 'only relax compiler data alignment'):
            strip_objects(compiled, unit)

    def test_odd_input_alignment_needs_byte_objects(self):
        # player_death (merged into player.cpp by loop11 mH2) had the only byte-only .sbss: its manifest and a
        # hand-built object of its layout keep the acceptance half running.
        unit, description = elf_fixture.load('player_death')
        compiled = elf_fixture.build(description)
        section = Elf32(strip_objects(compiled, unit)).sections
        self.assertEqual([s['alignment'] for s in section if s['name'] == '.sbss'], [1])
        # The fade object itself (20 bytes) may not sit at an odd address, in the fixture or the merged unit.
        for compiled, unit in ((compiled, unit), ((self.build / 'units/player/compiled.o').read_bytes(),
                                                  json.loads((CONFIG / 'player.json').read_text()))):
            next(s for s in unit['sections'] if s['name'] == '.bss')['input_alignment'] = 1
            with self.assertRaisesRegex(ValueError, 'natural alignment'):
                strip_objects(compiled, unit)

    def test_file_duplicate_references_go_to_the_original_copy(self):
        compiled = (self.build / 'units/AIObject/compiled.o').read_bytes()
        unit = json.loads((CONFIG / 'AIObject.json').read_text())
        after = Elf32(strip_objects(compiled, unit))
        # A global function and a file-local type record: the dropped copy keeps its binding under another name.
        for name, binding in (('__dt__9CAIObjectFv', 1), ('__RTTI__9CAIObject', 0)):
            self.assertIn(name, unit['file_duplicates'])
            self.assertEqual([s['binding'] for s in after.symbols() if s['name'] == name + '$duplicate'], [binding])
            self.assertEqual([s['section'] for s in after.symbols() if s['name'] == name], [0])

    def weak_duplicate_unit(self):
        compiled = (self.build / 'units/hierobject/compiled.o').read_bytes()
        return compiled, json.loads((CONFIG / 'hierobject.json').read_text())

    def test_weak_duplicate_references_go_to_the_original_copy(self):
        compiled, unit = self.weak_duplicate_unit()
        name = '__dt__17CAttachableObjectFv'
        self.assertIn(name, unit['weak_duplicates'])
        before, after = Elf32(compiled), Elf32(strip_objects(compiled, unit))
        defined = [s for s in after.symbols() if s['name'] == name + '$duplicate']
        self.assertEqual([(s['binding'], s['type']) for s in defined], [(2, 2)])
        self.assertEqual([s['section'] for s in after.symbols() if s['name'] == name], [0])
        # The kept functions' exception actions destroy the base object with it.
        self.assertIn(name, [s['name'] for s in relocation_targets(before, 'extab')])
        targets = [s for s in relocation_targets(after, 'extab') if s['name'].startswith(name)]
        self.assertTrue(targets)
        self.assertTrue(all(s['name'] == name and not s['section'] for s in targets))
        self.assertEqual(before.contents(before.sections[1]), after.contents(after.sections[1]))

    def test_weak_duplicate_needs_a_retained_weak_original(self):
        _, unit = self.weak_duplicate_unit()
        validate_units(self.original, [unit])
        for mutate in (lambda u: u['externals'].pop(u['weak_duplicates'][0]),
                       lambda u: u.update(strip_unused=False),
                       lambda u: u.update(weak_duplicates=['AnimUpdate__13CStaticObjectFf'])):
            mutated = json.loads(json.dumps(unit))
            mutate(mutated)
            with self.assertRaisesRegex(ValueError, 'Weak duplicate lacks one retained original copy|Function-symbol'):
                validate_units(self.original, [mutated])

    def test_weak_duplicate_must_be_compiled_weak(self):
        compiled, unit = self.weak_duplicate_unit()
        unit['weak_duplicates'] = ['GetAttachPointMatrix__11CHierObjectFiR7CMatrix']
        with self.assertRaisesRegex(ValueError, 'not one compiled weak function'):
            strip_objects(compiled, unit)

    def weak_data_duplicate_unit(self):
        # compartment_ctor was merged into compartment.cpp, which places the table's zero-filled copy.
        unit, description = elf_fixture.load('compartment_ctor')
        return elf_fixture.build(description), unit

    def test_weak_data_duplicate_references_go_to_the_original_copy(self):
        compiled, unit = self.weak_data_duplicate_unit()
        name = '__vt__10ISceneNode'
        self.assertIn(name, unit['weak_duplicates'])
        # .data holds the compiled weak vtable; with the shared ISceneNode header the
        # weak inline copies may also bring .sdata2, which is stripped as well.
        self.assertIn('.data', unit['stripped_sections'])
        self.assertLessEqual(set(unit['stripped_sections']), {'.data', '.sdata2'})
        after = Elf32(strip_objects(compiled, unit))
        defined = [s for s in after.symbols() if s['name'] == name + '$duplicate']
        self.assertEqual([(s['binding'], s['type']) for s in defined], [(2, 1)])
        targets = [s for s in relocation_targets(after, '.text') if s['name'].startswith(name)]
        self.assertTrue(targets)
        self.assertTrue(all(s['name'] == name and not s['section'] for s in targets))
        validate_object(after, unit)

    def test_weak_data_duplicate_must_be_listed(self):
        compiled, unit = self.weak_data_duplicate_unit()
        unit['weak_duplicates'].remove('__vt__10ISceneNode')
        with self.assertRaisesRegex(ValueError, 'Unexpected compiler dependencies'):
            validate_object(Elf32(strip_objects(compiled, unit)), unit)

    def test_weak_data_duplicate_must_be_compiled_weak(self):
        compiled, unit = self.weak_data_duplicate_unit()
        unit['weak_duplicates'].append('@9')
        with self.assertRaisesRegex(ValueError, 'not one compiled weak function or data object'):
            strip_objects(compiled, unit)

    def global_vtable_duplicate_unit(self):
        # volume_query_test as it was without RTTI: the unit now owns the tables itself.
        unit, description = elf_fixture.load('volume_query_test')
        return elf_fixture.build(description), unit

    def test_global_vtable_duplicate_goes_to_the_weak_original(self):
        compiled, unit = self.global_vtable_duplicate_unit()
        name = '__vt__7IVolume'
        compiled_table = [s for s in Elf32(compiled).symbols() if s['name'] == name and s['section']]
        self.assertEqual([s['binding'] for s in compiled_table], [1])  # compiled global
        self.assertEqual(unit['stripped_sections'], ['.data'])
        after = Elf32(strip_objects(compiled, unit))
        targets = [s for s in relocation_targets(after, '.text') if s['name'].startswith(name)]
        self.assertTrue(targets)
        self.assertTrue(all(s['name'] == name and not s['section'] for s in targets))
        validate_object(after, unit)

    def test_only_virtual_tables_may_be_compiled_global(self):
        compiled = (self.build / 'units/AIObject/compiled.o').read_bytes()
        unit = json.loads((CONFIG / 'AIObject.json').read_text())
        unit['weak_duplicates'] = ['SetTarget__9CAIObjectFP9CAIObject']  # a global function
        with self.assertRaisesRegex(ValueError, 'not one compiled weak function or data object'):
            strip_objects(compiled, unit)

    def test_global_vtable_duplicate_needs_a_weak_original(self):
        _, unit = self.global_vtable_duplicate_unit()
        unit['weak_duplicates'] = ['__vt__9CAIDoodad']  # global in the original
        unit['externals']['__vt__9CAIDoodad'] = '0x80183620'
        with self.assertRaisesRegex(ValueError, 'lacks one retained original copy'):
            validate_units(self.original, [unit])

    def test_unknown_object_fails(self):
        with self.assertRaisesRegex(ValueError, 'not one compiler object'):
            strip_objects(self.compiled, self.mutated('.sbss', ['NoSuchObject']))



class PoolReferences(unittest.TestCase):
    """player_sqrtf linked its .sdata2 constants inside player.cpp's pool.

    The unit was merged into player.cpp; its manifest and a hand-built object of
    its layout (tests/fixtures) keep the checks running. The pool items' bytes
    are read from the original at their addresses."""

    @classmethod
    def setUpClass(cls):
        if not (ROOT / 'orig/GMFE69/Moh2RelGC.elf').exists():
            raise unittest.SkipTest('Original executable is not imported')
        cls.original_path, cls.original = load_target()
        cls.unit, description = elf_fixture.load('player_sqrtf')
        sdata2 = bytearray(24)
        target = next(s for s in cls.original.sections if s['name'] == '.sdata2')
        for reference in cls.unit['pool_references']:
            at = int(reference['address'], 16) - target['address']
            sdata2[reference['offset']:reference['offset'] + reference['size']] = \
                cls.original.contents(target)[at:at + reference['size']]
        cls.compiled = elf_fixture.build(description, {'.sdata2': bytes(sdata2)})

    def copy(self):
        return json.loads(json.dumps(self.unit))

    def test_references_use_the_original_addresses(self):
        obj = Elf32(strip_objects(self.compiled, self.unit))
        targets = list(relocation_targets(obj, '.text'))
        names = sorted({s['name'] for s in targets if s['name'].startswith('__pool_')})
        self.assertEqual(names, ['__pool_80350540', '__pool_80350548', '__pool_80350550'])
        self.assertTrue(all(not s['section'] for s in targets))
        validate_object(obj, self.unit)

    def test_items_equal_the_original(self):
        validate_units(self.original, [self.unit])
        check_pool(self.original, Elf32(self.compiled), self.unit)

    def test_a_changed_constant_fails(self):
        obj = Elf32(self.compiled)
        section = next(s for s in obj.sections if s['name'] == '.sdata2')
        data = bytearray(self.compiled)
        data[section['offset'] + 16] ^= 1  # 3.0 becomes another double
        with self.assertRaisesRegex(ValueError, 'Pool item differs from the original'):
            check_pool(self.original, Elf32(bytes(data)), self.unit)

    def test_another_address_fails(self):
        unit = self.copy()
        unit['pool_references'][0]['address'] = '0x80350544'  # the 5.0f between them
        with self.assertRaisesRegex(ValueError, 'Pool item differs from the original'):
            check_pool(self.original, Elf32(self.compiled), unit)

    def test_a_partial_object_fails(self):
        unit = self.copy()
        unit['pool_references'][1]['size'] = 4
        with self.assertRaisesRegex(ValueError, 'Pool item size differs'):
            check_pool(self.original, Elf32(self.compiled), unit)

    def test_an_unlisted_reference_fails(self):
        unit = self.copy()
        unit['pool_references'].pop()
        with self.assertRaisesRegex(ValueError, 'pooled item that is not listed'):
            validate_object(Elf32(strip_objects(self.compiled, unit)), unit)

    def test_invalid_manifests_fail(self):
        mutations = [
            (lambda u: u['pool_references'][0].update(address='0x800a4d48'), 'outside the original section'),
            (lambda u: u['pool_references'][1].update(offset=12, size=8), 'overlap'),
            (lambda u: u['sections'].append({'name': '.sdata2', 'address': '0x80350540', 'size': 24, 'type': 1}),
             'not distinct'),
            (lambda u: u['pool_references'][0].update(section='.rodata'), 'Invalid pool reference'),
        ]
        for mutate, message in mutations:
            unit = self.copy()
            mutate(unit)
            with self.assertRaisesRegex(ValueError, message):
                validate_units(self.original, [unit])


class ZeroFillPoolReferences(unittest.TestCase):
    """A pooled .sbss2: dmesh's zero GXColor initializer linked to the original's copy instead of placed by the unit."""

    @classmethod
    def setUpClass(cls):
        path = ROOT / 'build/reconstruction/units/dmesh/compiled.o'
        if not path.exists():
            raise unittest.SkipTest('Run reconstruct.py first')
        cls.original_path, cls.original = load_target()
        cls.unit = json.loads((CONFIG / 'dmesh.json').read_text())
        cls.compiled = path.read_bytes()
        # dmesh places its .sbss2; the same unit with the section pooled is the case under test.
        cls.unit['sections'] = [m for m in cls.unit['sections'] if m['name'] != '.sbss2']
        cls.unit['pooled_sections'] = ['.sbss2']
        cls.unit['pool_references'] = [{'section': '.sbss2', 'offset': 0, 'size': 4, 'address': '0x80351cc8'}]

    def test_zero_fill_item_links_to_the_original_address(self):
        validate_units(self.original, [self.unit])
        check_pool(self.original, Elf32(self.compiled), self.unit)
        obj = Elf32(strip_objects(self.compiled, self.unit))
        names = {s['name'] for s in relocation_targets(obj, '.text') if s['name'].startswith('__pool_')}
        self.assertEqual(names, {'__pool_80351cc8'})

    def test_a_reference_outside_the_zero_fill_section_fails(self):
        unit = json.loads(json.dumps(self.unit))
        unit['pool_references'][0]['address'] = '0x80351cd0'  # past the 12-byte .sbss2
        with self.assertRaisesRegex(ValueError, 'outside the original section'):
            validate_units(self.original, [unit])


class PlacedPoolRun(unittest.TestCase):
    """A unit that places a run of its file's .rodata pool (decision (br)) and refers to the rest.

    No unit does now (bsbifunc.cpp, the last one, is whole), so the case is made from its object: the run from
    0x8016e9e0 to the IVisitor type name stays placed, and the prime list before it and the two class names after
    it become pool references."""

    @classmethod
    def setUpClass(cls):
        path = ROOT / 'build/reconstruction/units/bsbifunc/compiled.o'
        if not path.exists():
            raise unittest.SkipTest('Run reconstruct.py first')
        cls.original_path, cls.original = load_target()
        cls.unit = json.loads((CONFIG / 'bsbifunc.json').read_text())
        rodata = next(s for s in cls.unit['sections'] if s['name'] == '.rodata')
        rodata.update(address='0x8016e9e0', size=540, linked_offset=0x1c0, linked_size=rodata['size'])
        cls.unit['pooled_sections'] = []
        # The strings of the functions before the run, the prime list, and what follows the run.
        items = [(0, 0x6c), (0x6c, 0x28), (0x94, 0x44), (0xd8, 0xa), (0xe4, 0x61), (0x148, 0x30), (0x178, 0x38),
                 (0x1b0, 0xe), (0x3f8, 0xd), (0x408, 0xe)]
        cls.unit['pool_references'] = [{'section': '.rodata', 'offset': offset, 'size': size,
                                        'address': hex(0x8016e820 + offset)} for offset, size in items]
        cls.compiled = path.read_bytes()

    def copy(self):
        return json.loads(json.dumps(self.unit))

    def test_the_run_is_placed_and_the_rest_are_pool_references(self):
        rodata = next(s for s in self.unit['sections'] if s['name'] == '.rodata')
        self.assertEqual((rodata['address'], rodata['linked_offset'], rodata['size']), ('0x8016e9e0', 0x1c0, 540))
        self.assertNotIn('.rodata', self.unit['pooled_sections'])
        validate_units(self.original, [self.unit])
        check_pool(self.original, Elf32(self.compiled), self.unit)
        obj = Elf32(strip_objects(self.compiled, self.unit))
        # The prime list from code, the two class names from their .sdata type records.
        self.assertIn('__pool_8016e820', {s['name'] for s in relocation_targets(obj, '.text')})
        self.assertTrue({'__pool_8016ec18', '__pool_8016ec28'} <= {s['name'] for s in relocation_targets(obj, '.sdata')})
        validate_object(obj, self.unit)

    def test_a_reference_inside_the_kept_slice_fails(self):
        unit = self.copy()
        unit['pool_references'].append({'section': '.rodata', 'offset': 0x1c0, 'size': 54, 'address': '0x8016e9e0'})
        with self.assertRaisesRegex(ValueError, "inside its section's kept slice"):
            validate_units(self.original, [unit])

    def test_an_unlisted_reference_outside_the_slice_fails(self):
        unit = self.copy()
        unit['pool_references'] = [r for r in unit['pool_references'] if r['address'] != '0x8016ec28']
        with self.assertRaisesRegex(ValueError, 'Retained code or data references trimmed data'):
            validate_object(Elf32(strip_objects(self.compiled, unit)), unit)

    def test_port_unit_drafts_the_longest_own_run(self):
        from port_unit import owned_elsewhere, pool_run
        obj = Elf32(self.compiled)
        section = next(s for s in obj.sections if s['name'] == '.rodata')
        # References of the section as a whole pool; the last two lie at another base than the rest, which ends the run.
        pool = {('.rodata', 0, 108): 0x8016e820, ('.rodata', 448, 54): 0x8016e9e0, ('.rodata', 504, 73): 0x8016ea18,
                ('.rodata', 580, 66): 0x8016ea64, ('.rodata', 988, 13): 0x8016ec18, ('.rodata', 1004, 14): 0x8016ec28}
        self.assertEqual(owned_elsewhere('bsbifunc'), [r for r in owned_elsewhere('bsbifunc')
                                                       if not 0x8016e820 <= r[0] < 0x8016ec36])
        owned = [(0x8016e820, 0x8016e9de)]  # the head items, as if other units placed them
        self.assertEqual(pool_run(obj, section, pool, self.original, owned), (448, 988, 0x8016e820))
        # Without other units' ownership the run would take their head items too.
        self.assertEqual(pool_run(obj, section, pool, self.original, []), (0, 988, 0x8016e820))


class ForeignTypeRecords(unittest.TestCase):
    """player (the merged player.cpp) compiles the type records of weak tables it drops between its own
    .sdata objects; only other files' records hold those names, and port_unit drafts them as stripped."""

    def test_player_drops_the_records_other_files_place(self):
        path = ROOT / 'build/reconstruction/units/player/compiled.o'
        if not path.exists():
            self.skipTest('Run reconstruct.py first')
        from port_unit import Original, foreign_type_records
        unit = json.loads((CONFIG / 'player.json').read_text())
        _, elf = load_target()
        obj = Elf32(path.read_bytes())
        records = foreign_type_records(obj, Original(elf), unit['original_file_index'])
        stripped = {s['name']: set(s.get('stripped_objects', [])) for s in unit['sections']}
        self.assertEqual(records, stripped['.sdata'])
        self.assertNotIn('__RTTI__13CPlayerObject', records)
        # CFadeOut's base list goes with its record, out of .data. Its compiler number (@N) moves whenever the
        # unit's headers change, so the label is looked up from the object rather than written here.
        base_list = rtti_base_lists(obj, {'__RTTI__8CFadeOut'})
        self.assertEqual(len(base_list), 1)
        self.assertEqual(rtti_base_lists(obj, records), base_list)
        self.assertLessEqual(base_list, stripped['.data'])
        self.assertEqual(foreign_type_records(obj, Original(elf), None), set())


class FileStatics(unittest.TestCase):
    """Decision (cn): a file static or static function that only file-duplicate code uses links to its own file
    record's local, so port_unit drafts it as an external + local external, not undefined_in_discarded_code."""

    class Fake:
        def __init__(self, globals_):
            self.globals_ = globals_

        def globals(self, name):
            return [{'address': a} for a in self.globals_.get(name, [])]

    def test_a_static_links_to_the_file_record(self):
        from port_unit import resolve_externals
        original = self.Fake({'g_Shared': [0x80001000], 'g_Twice': [0x80002000, 0x80003000]})
        locals_ = {'g_Static': [{'address': 0x80004000}], 'g_Shared': [{'address': 0x80005000}],
                   'g_Ambiguous': [{'address': 0x80006000}, {'address': 0x80007000}]}
        externals = resolve_externals(['g_Shared', 'g_Static', 'g_Twice', 'g_Ambiguous', 'g_Matched', 'g_Missing'],
                                      {'g_Matched': 0x80008000}, original, locals_)
        self.assertEqual(externals, {'g_Matched': 0x80008000, 'g_Shared': 0x80001000, 'g_Static': 0x80004000})

    def test_a_fragment_drafts_its_statics(self):
        if not (ROOT / 'orig/GMFE69/Moh2RelGC.elf').exists():
            self.skipTest('Original executable is not imported')
        from port_unit import Original, resolve_externals
        unit, _ = elf_fixture.load('compartment_initclass')
        _, elf = load_target()
        original = Original(elf)
        statics = unit['local_externals']
        self.assertIn('g_LightPool', statics)
        externals = resolve_externals(statics, {}, original, original.locals_of(unit['original_file_index']))
        self.assertEqual({k: hex(v) for k, v in externals.items()}, {k: unit['externals'][k] for k in statics})
        self.assertEqual(unit['undefined_in_discarded_code'], [])
        self.assertLessEqual({'g_pScreen', 'g_pRenderList'}, set(unit['sda_externals']))


class StrippedAlignment(unittest.TestCase):
    """Decision (bf): kept objects after a stripped one keep their alignment."""

    def test_a_dropped_constant_leaves_the_hole_before_a_double(self):
        # A 4-byte float, a dropped 4-byte constant, an 8-aligned double, a float.
        bounds, stripped, alignments = [(0, 4), (4, 8), (8, 16), (16, 20)], [False, True, False, False], [4, 4, 8, 4]
        starts, remap, size = offset_map(bounds, stripped, 20, alignments)
        self.assertEqual([starts[i] for i in range(4)], [0, 20, 8, 16])
        self.assertEqual((remap(12), remap(20), size), (12, 24, 24))
        # Without the alignment the double would close up to +4.
        self.assertEqual(offset_map(bounds, stripped, 20)[0][2], 4)

    def test_alignment_is_that_of_size_and_compiled_offset(self):
        class Fake:
            def symbols(self):
                return [dict(section=1, type=1, address=a, size=n) for a, n in ((0, 4), (4, 4), (8, 8), (16, 12))]
        section = {'index': 1, 'alignment': 8}
        self.assertEqual(chunk_alignments(Fake(), section, [(0, 4), (4, 8), (8, 16), (16, 28)]), [4, 4, 8, 4])
        self.assertEqual(chunk_alignments(Fake(), dict(section, alignment=4), [(8, 16)]), [4])

    def test_a_compiled_double_keeps_its_offset(self):
        # alarm's .sdata2: @69 float, @70 float at +4, @71 and @72 doubles at +8 and +0x10.
        path = ROOT / 'build/reconstruction/units/alarm/compiled.o'
        if not path.exists():
            self.skipTest('Run reconstruct.py first')
        unit = json.loads((CONFIG / 'alarm.json').read_text())
        sdata2 = next(s for s in unit['sections'] if s['name'] == '.sdata2')
        sdata2.update(stripped_objects=['@70'], linked_offset=0, size=24, linked_size=28)
        compiled = Elf32(path.read_bytes())
        obj = Elf32(strip_objects(path.read_bytes(), unit))
        before = next(s for s in compiled.sections if s['name'] == '.sdata2')
        after = next(s for s in obj.sections if s['name'] == '.sdata2')
        offsets = {s['name']: s['address'] for s in obj.symbols() if s['section'] == after['index'] and s['type'] == 1}
        self.assertEqual(offsets, {'@69': 0, '@71': 8, '@72': 16, '@70': 24})
        self.assertEqual(after['size'], 28)  # grown by the hole at +4
        old, new = compiled.contents(before), obj.contents(after)
        self.assertEqual(new, old[:4] + bytes(4) + old[8:24] + old[4:8])


class ZeroFilledDuplicates(unittest.TestCase):
    """skybox compiles ISceneNode's weak table between its own .data objects (decision (ca)).

    The config strips it; zero-filling it instead keeps it in place as zeros, as
    the original linker did with compartment.cpp's duplicate tables."""

    @classmethod
    def setUpClass(cls):
        path = ROOT / 'build/reconstruction/units/skybox/compiled.o'
        if not path.exists():
            raise unittest.SkipTest('Run reconstruct.py first')
        cls.unit = json.loads((CONFIG / 'skybox.json').read_text())
        data = next(s for s in cls.unit['sections'] if s['name'] == '.data')
        data['stripped_objects'].remove('__vt__10ISceneNode')
        data['size'] = 596  # with the table; CRenderBin's weak table stays stripped
        cls.compiled = path.read_bytes()
        obj = Elf32(cls.compiled)
        cls.table = next(s for s in obj.symbols() if s['name'] == '__vt__10ISceneNode')
        cls.entry = {'unit': 'skybox', 'section': '.data', 'object': '__vt__10ISceneNode', 'size': 220,
                     'compiled_sha256': zero_fill_fingerprint(obj, cls.table)}

    def fill(self, **changes):
        return strip_objects(self.compiled, self.unit, zero_fills=[dict(self.entry, **changes)])

    def test_the_table_stays_in_place_as_zeros(self):
        obj = Elf32(self.fill())
        section = next(s for s in obj.sections if s['name'] == '.data')
        start = self.table['address']
        self.assertEqual(obj.contents(section)[start:start + 220], bytes(220))
        copy = next(s for s in obj.symbols() if s['name'] == '__vt__10ISceneNode$duplicate')
        self.assertEqual((copy['section'], copy['address']), (section['index'], start))
        # Its relocations write 0 and keep no function alive.
        symbols = list(obj.symbols())
        inside = []
        for rela in obj.sections:
            if rela['type'] == 4 and rela['info'] == section['index']:
                for offset in range(0, rela['size'], 12):
                    where, info, addend = struct.unpack_from('>IIi', obj.contents(rela), offset)
                    if start <= where < start + 220:
                        inside.append((symbols[info >> 8]['name'], symbols[info >> 8]['section'],
                                       symbols[info >> 8]['address'], addend))
        self.assertTrue(inside)
        self.assertEqual(set(inside), {(ZERO_SYMBOL, SHN_ABS, 0, 0)})
        validate_object(obj, self.unit)

    def test_other_compiler_output_fails(self):
        with self.assertRaisesRegex(ValueError, 'not the listed compiler output'):
            self.fill(compiled_sha256='0' * 64)
        data = bytearray(self.compiled)
        section = next(s for s in Elf32(self.compiled).sections if s['name'] == '.data')
        data[section['offset'] + self.table['address'] + 4] ^= 1
        with self.assertRaisesRegex(ValueError, 'not the listed compiler output'):
            strip_objects(bytes(data), self.unit, zero_fills=[self.entry])

    def test_only_a_listed_duplicate_of_its_size_in_kept_data(self):
        unit = json.loads(json.dumps(self.unit))
        unit['weak_duplicates'].remove('__vt__10ISceneNode')
        with self.assertRaisesRegex(ValueError, 'not a duplicate in a placed data section'):
            strip_objects(self.compiled, unit, zero_fills=[self.entry])
        with self.assertRaisesRegex(ValueError, 'not one compiled data object of its size'):
            self.fill(size=216)
        stripped = json.loads((CONFIG / 'skybox.json').read_text())
        with self.assertRaisesRegex(ValueError, 'not a duplicate in a placed data section'):
            strip_objects(self.compiled, stripped, zero_fills=[self.entry])
        trimmed = json.loads(json.dumps(self.unit))
        data = next(s for s in trimmed['sections'] if s['name'] == '.data')
        data['size'] = self.table['address']
        with self.assertRaisesRegex(ValueError, 'outside the kept data'):
            strip_objects(self.compiled, trimmed, zero_fills=[self.entry])

    def test_the_checked_in_list_is_valid(self):
        entries = load_zero_fills()
        project = json.loads((CONFIG / 'project.json').read_text())
        units = {json.loads((CONFIG / name).read_text())['id'] for name in project['units']}
        self.assertTrue({e['unit'] for e in entries} <= units)


if __name__ == '__main__':
    unittest.main()
