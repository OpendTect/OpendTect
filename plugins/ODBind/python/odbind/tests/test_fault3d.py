import pytest
import numpy as np
from odbind.fault3d import Fault3D

def test_Fault3D_sticks(survey):
    # F3 Demo has one fault, interpreted on 13 sticks, each on an inline
    fault = Fault3D(survey, 'Fault A')
    assert len(fault) == fault.info()['stick_count'] == 13

    inlines = [102, 118, 138, 158, 178, 198, 218, 238, 258, 278, 298, 318, 338]
    sizes = [12, 17, 19, 17, 16, 19, 17, 18, 17, 15, 16, 13, 11]
    crlrg = survey.crlrange
    zrg = survey.zrange
    for idx in range(len(fault)):
        stick = fault[idx]
        assert stick['x'].size == stick['y'].size == stick['z'].size == sizes[idx]
        for x, y in zip(stick['x'], stick['y']):
            inl, crl = survey.bin(x, y)
            assert inl == inlines[idx]
            assert crlrg[0] <= crl <= crlrg[1]

        # Z is returned as stored: two-way time in seconds, the survey's Z range is in milliseconds
        assert np.all(stick['z']*1000 > zrg[0]) and np.all(stick['z']*1000 < zrg[1])

    first = fault[0]
    assert first['x'][0] == pytest.approx(624690.0625)
    assert first['y'][0] == pytest.approx(6074133.0)
    assert first['z'][0] == pytest.approx(0.29446, abs=1e-5)
    np.testing.assert_allclose(fault[-1]['x'], fault[12]['x'])
    with pytest.raises(IndexError):
        fault[13]
