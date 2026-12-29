#!/usr/bin/env python3
"""M3: rotate M2's integrated three-material-part upper as a rigid unit.

Uses the existing M2 3MF directly so all six meshes remain byte-identical.
No external dependencies. Produces a Bambu project, not sliced G-code.
"""
from pathlib import Path
import hashlib
import json
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT.parent / 'm2' / 'Zolee_Sofar_Gateway_M2.3mf'
TARGET = ROOT / 'Zolee_Sofar_Gateway_M3_Edge_legacy.3mf'
CORE = 'http://schemas.microsoft.com/3dmanufacturing/core/2015/02'
PROD = 'http://schemas.microsoft.com/3dmanufacturing/production/2015/06'
ET.register_namespace('', CORE)
ET.register_namespace('p', PROD)
q = lambda tag: f'{{{CORE}}}{tag}'
MODEL = '3D/3dmodel.model'
CONFIG = 'Metadata/model_settings.config'
PROFILE = 'Metadata/project_settings.config'

# 0.4 mm nozzle, 0.16 mm layers: fewer optical-layer colour swaps than 0.12 mm
# and a sensible line width for the 1.2 mm vertical windows. Leave the other
# three geometries/orientations unchanged, with a robust PETG shell profile.
GENERAL = {
    'printer_model': 'Bambu Lab P1S',
    'printer_variant': '0.4',
    'printer_settings_id': 'Bambu Lab P1S 0.4 nozzle',
    'print_settings_id': '0.16mm High Quality @BBL X1C',
    'nozzle_diameter': ['0.4'],
    'bed_exclude_area': ['0x0', '18x0', '18x28', '0x28'],
    'layer_height': '0.16', 'initial_layer_print_height': '0.20',
    'wall_generator': 'arachne',
    'line_width': '0.42', 'outer_wall_line_width': '0.42',
    'inner_wall_line_width': '0.42', 'internal_solid_infill_line_width': '0.42',
    'initial_layer_line_width': '0.45',
    'wall_loops': '5', 'sparse_infill_density': '20%',
    'sparse_infill_pattern': 'gyroid', 'top_shell_layers': '5', 'bottom_shell_layers': '5',
    'outer_wall_speed': '45', 'inner_wall_speed': '60', 'sparse_infill_speed': '65',
    'internal_solid_infill_speed': '40', 'top_surface_speed': '30', 'gap_infill_speed': '25',
    'initial_layer_speed': '20', 'initial_layer_infill_speed': '25',
    'bridge_speed': '20', 'default_acceleration': '2500',
    'outer_wall_acceleration': '1000', 'initial_layer_acceleration': '500',
    'top_surface_acceleration': '1000', 'travel_speed': '180',
    'seam_position': 'back', 'ironing_type': 'no ironing',
    'brim_type': 'outer_only', 'brim_width': '3', 'brim_object_gap': '0.1',
    'print_sequence': 'by layer',
    # Keep the purge out of transparent parts (including solid infill).
    'enable_prime_tower': '1', 'prime_tower_width': '35', 'prime_tower_brim_width': '3',
    'flush_into_infill': '0', 'flush_into_objects': '0', 'flush_into_support': '0',
    'flush_volumes_matrix': ['0', '500', '180', '0'], 'flush_multiplier': ['1'],
    # Starting values for the same-family Prof. Lab PETG, not calibrated flow.
    'filament_settings_id': ['Generic PETG', 'Generic PETG'],
    'filament_type': ['PETG', 'PETG'], 'filament_colour': ['#888A8C', '#F3F8FC'],
    'nozzle_temperature': ['240', '245'], 'nozzle_temperature_initial_layer': ['245', '245'],
    'hot_plate_temp': ['80', '80'], 'hot_plate_temp_initial_layer': ['80', '80'],
    'textured_plate_temp': ['80', '80'], 'textured_plate_temp_initial_layer': ['80', '80'],
    'filament_max_volumetric_speed': ['6', '3'],
    'fan_min_speed': ['25', '15'], 'fan_max_speed': ['50', '30'],
    'overhang_fan_speed': ['70', '65'], 'close_fan_the_first_x_layers': ['3', '3'],
}
SUPPORT = {
    'enable_support': '1', 'support_type': 'normal(auto)', 'support_style': 'default',
    # The upper horizontal side wall and internal screw/LED features still need
    # support. The vertical optical faces themselves do not need a support roof.
    'support_threshold_angle': '30', 'support_on_build_plate_only': '0',
    'support_top_z_distance': '0.32', 'support_bottom_z_distance': '0.32',
    'support_object_xy_distance': '0.45', 'support_interface_top_layers': '2',
    'support_interface_bottom_layers': '2', 'support_interface_spacing': '0.6',
    'support_base_pattern_spacing': '3', 'support_interface_speed': '25',
    'support_speed': '40', 'support_filament': '1', 'support_interface_filament': '1',
}
UPPER = {
    **SUPPORT,
    # Solid at object level too, so no optical voids even if a Studio version
    # drops individual part overrides. Walls are already mostly fully dense.
    'sparse_infill_density': '100%', 'sparse_infill_pattern': 'rectilinear',
    'wall_loops': '4', 'top_shell_layers': '6', 'bottom_shell_layers': '6',
    'outer_wall_speed': '20', 'inner_wall_speed': '25', 'sparse_infill_speed': '20',
    'internal_solid_infill_speed': '20', 'top_surface_speed': '20',
    'gap_infill_speed': '18', 'bridge_speed': '15',
    'ironing_type': 'no ironing', 'seam_position': 'back',
    'brim_type': 'outer_only', 'brim_width': '10', 'brim_object_gap': '0.10',
    'flush_into_infill': '0', 'flush_into_objects': '0', 'flush_into_support': '0',
}
OPTIC = {
    'sparse_infill_density': '100%', 'sparse_infill_pattern': 'rectilinear',
    'top_shell_layers': '10', 'bottom_shell_layers': '10', 'wall_loops': '2',
    'outer_wall_speed': '20', 'inner_wall_speed': '20', 'sparse_infill_speed': '18',
    'internal_solid_infill_speed': '18', 'top_surface_speed': '20',
    'gap_infill_speed': '15', 'bridge_speed': '15', 'ironing_type': 'no ironing',
    'top_surface_pattern': 'monotonic', 'bottom_surface_pattern': 'monotonic',
}


def xml(node):
    return ET.tostring(node, encoding='utf-8', xml_declaration=True)


def set_meta(node, values):
    for key, value in values.items():
        for item in list(node.findall('metadata')):
            if item.get('key') == key:
                node.remove(item)
        new = ET.Element('metadata', key=key, value=str(value))
        first_non_meta = next((i for i, child in enumerate(node) if child.tag != 'metadata'), len(node))
        node.insert(first_non_meta, new)


def strip_settings(node, keep):
    for item in list(node.findall('metadata')):
        if item.get('key') and item.get('key') not in keep:
            node.remove(item)


def meta(node):
    return {m.get('key'): m.get('value') for m in node.findall('metadata') if m.get('key')}


def matrix(s):
    return list(map(float, s.split()))


def transform(v, m):
    # 3MF row-vector convention: x',y',z' = point * M + translation.
    return tuple(sum(v[k] * m[k*3+j] for k in range(3)) + m[9+j] for j in range(3))


def vertices(z, component):
    root = ET.fromstring(z.read(component.get(f'{{{PROD}}}path').lstrip('/')))
    m = matrix(component.get('transform'))
    return [transform(tuple(float(v.get(a)) for a in ('x', 'y', 'z')), m)
            for v in root.findall(f'.//{q("vertex")}')]


def bounds(vs):
    return [(min(col), max(col)) for col in zip(*vs)]


def verify(source, target):
    with zipfile.ZipFile(source) as a, zipfile.ZipFile(target) as b:
        assert b.testzip() is None
        assert a.namelist() == b.namelist()
        for n in a.namelist():
            if n not in (MODEL, CONFIG, PROFILE):
                assert a.read(n) == b.read(n), n
        m = ET.fromstring(b.read(MODEL)); old = ET.fromstring(a.read(MODEL))
        cfg = ET.fromstring(b.read(CONFIG)); p = json.loads(b.read(PROFILE))
        objects = {o.get('id'): o for o in m.findall(f'.//{q("resources")}/{q("object")}')}
        items = {i.get('objectid'): i for i in m.findall(f'.//{q("build")}/{q("item")}')}
        old_items = {i.get('objectid'): i for i in old.findall(f'.//{q("build")}/{q("item")}')}
        assert set(items) == {'101', '102', '103', '104'}
        assert len(objects['102'].find(q('components'))) == 3
        assert all(items[k].get('transform') == old_items[k].get('transform') for k in items if k != '102')
        rectangles = []
        for oid, obj in objects.items():
            mat = matrix(items[oid].get('transform'))
            # proper orthonormal rotation, no scaling/reflection
            for i in range(3):
                for j in range(3):
                    assert abs(sum(mat[i*3+k]*mat[j*3+k] for k in range(3)) - (i == j)) < 1e-8
            determinant = (mat[0]*(mat[4]*mat[8]-mat[5]*mat[7]) - mat[1]*(mat[3]*mat[8]-mat[5]*mat[6]) + mat[2]*(mat[3]*mat[7]-mat[4]*mat[6]))
            assert abs(determinant-1) < 1e-8
            part_bounds = []
            allv = []
            for comp in obj.find(q('components')):
                vs = [transform(v, mat) for v in vertices(b, comp)]
                part_bounds.append(bounds(vs)); allv += vs
            bo = bounds(allv)
            assert abs(bo[2][0]) < 0.00001 and bo[2][1] <= 250
            brim = 10 if oid == '102' else 3
            rect = (bo[0][0]-brim, bo[1][0]-brim, bo[0][1]+brim, bo[1][1]+brim)
            assert min(rect[:2]) > 0 and max(rect[2:]) < 256
            assert not (rect[0] < 18 and rect[1] < 28)
            for prev in rectangles:
                assert rect[0] > prev[2] or rect[2] < prev[0] or rect[1] > prev[3] or rect[3] < prev[1], (oid, rect, prev)
            rectangles.append(rect)
            assert rect[2] < 145, (oid, 'reserved right-hand prime tower region')
            print('Object', oid, 'XYZ bounds', [(round(a, 3), round(b, 3)) for a, b in bo], 'with brim', rect)
            if oid == '102':
                assert all(abs((b-a)-want) < 1e-4 for (a,b),want in zip(bo,(15,124,50)))
                for bb in part_bounds[1:]:
                    assert abs((bb[0][1]-bb[0][0])-1.2) < 1e-4  # vertical 1.2 mm lens
                    assert abs(bb[0][0]-bo[0][0]) < 1e-4  # flush with outer front face
                print('Optical Z ranges:', part_bounds[1][2], part_bounds[2][2])
                assert part_bounds[1][2][0] <= part_bounds[2][2][0] < part_bounds[2][2][1] <= part_bounds[1][2][1]
        shell = cfg.find("object[@id='102']")
        assert meta(shell)['sparse_infill_density'] == '100%'
        assert meta(shell)['enable_support'] == '1'
        assert meta(shell)['brim_width'] == '10'
        for part_id in ('22','23'):
            part = shell.find(f"part[@id='{part_id}']")
            assert meta(part)['sparse_infill_density'] == '100%' and meta(part)['extruder'] == '2'
        for oid in ('101','103','104'):
            assert meta(cfg.find(f"object[@id='{oid}']"))['enable_support']=='0'
        assert p['nozzle_diameter'] == ['0.4'] and p['layer_height'] == '0.16'
        assert p['flush_into_infill'] == '0' and p['flush_volumes_matrix'] == ['0','500','180','0']
        assert len(cfg.findall('plate')) == 1
    print('All meshes, component transforms, mating geometry and original M2 archive preserved.')
    print('M3 verified:', target.name, hashlib.sha256(target.read_bytes()).hexdigest())


def build():
    before = hashlib.sha256(SOURCE.read_bytes()).digest()
    with zipfile.ZipFile(SOURCE) as src:
        model = ET.fromstring(src.read(MODEL))
        for title in model.findall(q('metadata')):
            if title.get('name') == 'Title':
                title.text = 'Zolee Sofar Gateway M3 Edge - vertical integrated upper shell'
        upper = model.find(f'.//{q("item")}[@objectid="102"]')
        # -90 degrees around the long axis +Y: (x,y,z)->(-z,y,x).
        # M2 local -X edge rests at Z=0; face points towards -X. X=[100,115],
        # Y=[42,166], Z=[0,50]. Preserve every component-local transform.
        upper.set('transform', '0 0 1 0 1 0 -1 0 0 115 104 25')
        config = ET.fromstring(src.read(CONFIG))
        for obj in config.findall('object'):
            strip_settings(obj, {'name','extruder'})
            if obj.get('id') == '102':
                set_meta(obj, {'name': 'Felső héj – M3 élére állítva', **UPPER})
                for part in obj.findall('part'):
                    strip_settings(part, {'name','extruder','matrix'})
                    if part.get('id') in ('22','23'):
                        set_meta(part, OPTIC)
                    elif part.get('id') == '21':
                        set_meta(part, {'name': 'Felső héj – szürke PETG'})
            else:
                set_meta(obj, {'enable_support':'0'})
        set_meta(config.find('plate'), {'plater_name': 'P1S - Gateway M3 Edge - PETG / clear PETG'})
        profile = json.loads(src.read(PROFILE))
        for k in tuple(profile):
            if k.startswith('ironing_'):
                del profile[k]
        profile.update(GENERAL)
        profile.update(SUPPORT)
        replacements = {MODEL: xml(model), CONFIG: xml(config), PROFILE: json.dumps(profile, indent=2).encode()}
        with zipfile.ZipFile(TARGET, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as dst:
            for name in src.namelist():
                dst.writestr(name, replacements[name] if name in replacements else src.read(name))
    assert hashlib.sha256(SOURCE.read_bytes()).digest() == before
    verify(SOURCE, TARGET)


if __name__ == '__main__':
    build()
