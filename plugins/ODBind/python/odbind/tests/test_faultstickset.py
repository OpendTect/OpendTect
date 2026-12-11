import pytest
import numpy as np
from odbind.faultstickset import FaultStickSet

def make_sticks(survey, inlines):
    # One stick per inline, three points dipping across the crosslines
    # Z is two-way time in seconds, as getstick() returns it
    sticks = []
    for inl in inlines:
        xy = [survey.coords(inl, crl) for crl in (700, 720, 740)]
        sticks.append({
                        'x': np.array([pos[0] for pos in xy]),
                        'y': np.array([pos[1] for pos in xy]),
                        'z': np.array([0.6, 0.8, 1.0]),
                     })
    return sticks

def check_sticks(fss, sticks):
    assert len(fss) == fss.info()['stick_count'] == len(sticks)
    for idx, stick in enumerate(sticks):
        for key in ('x', 'y', 'z'):
            np.testing.assert_allclose(fss[idx][key], stick[key])

def test_FaultStickSet_create(survey):
    names = FaultStickSet.names(survey)
    assert 'pytest' not in names
    sticks = make_sticks(survey, [200, 250, 300])
    try:
        fss = FaultStickSet.create(survey, 'pytest', sticks)
        check_sticks(fss, sticks)
        assert 'pytest' in FaultStickSet.names(survey)
        check_sticks(FaultStickSet(survey, 'pytest'), sticks)
        for x, y in zip(sticks[0]['x'], sticks[0]['y']):
            assert survey.bin(x, y)[0] == 200
#
# overwrite=False and the stickset exists: nothing is written
        with pytest.raises(TypeError, match='pytest already exists and overwrite is disabled'):
            FaultStickSet.create(survey, 'pytest', make_sticks(survey, [400]))
        check_sticks(FaultStickSet(survey, 'pytest'), sticks)
#
# Refused before the existing stickset is removed, also with overwrite=True
        for bad in (np.inf, -np.inf, np.nan):
            for key in ('x', 'y', 'z'):
                badsticks = make_sticks(survey, [400])
                badsticks[0][key][1] = bad
                with pytest.raises(TypeError, match='undefined value'):
                    FaultStickSet.create(survey, 'pytest', badsticks, True)
        with pytest.raises(TypeError, match='at least one stick'):
            FaultStickSet.create(survey, 'pytest', [], True)
        with pytest.raises(TypeError, match='at least one point'):
            FaultStickSet.create(survey, 'pytest', [{'x': [], 'y': [], 'z': []}], True)
        badsticks = make_sticks(survey, [400])
        badsticks[0]['z'] = badsticks[0]['z'][:2]
        with pytest.raises(ValueError, match='same size'):
            FaultStickSet.create(survey, 'pytest', badsticks, True)
        check_sticks(FaultStickSet(survey, 'pytest'), sticks)
#
# overwrite=True replaces the stickset
        newsticks = make_sticks(survey, [400, 410])
        check_sticks(FaultStickSet.create(survey, 'pytest', newsticks, True), newsticks)
        check_sticks(FaultStickSet(survey, 'pytest'), newsticks)
    finally:
        FaultStickSet.delete(survey, ['pytest'])

    assert FaultStickSet.names(survey) == names
