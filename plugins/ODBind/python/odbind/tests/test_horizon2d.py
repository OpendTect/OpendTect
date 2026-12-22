import pytest
import time
import numpy as np
from odbind.horizon2d import Horizon2D
from odbind.geom2d import Geom2D

def make_z(survey, trcnrs):
    # Z in the unit getz() returns, every tenth trace undefined
    zrg = survey.zrange
    z = np.linspace(zrg[0]+0.25*(zrg[1]-zrg[0]), zrg[0]+0.75*(zrg[1]-zrg[0]), len(trcnrs), dtype=np.float32)
    z[::10] = np.nan
    return z

def get_geometry(survey, linenm):
    # 2D line geometries are read in the background after the survey is opened
    for count in range(100):
        if Geom2D(survey, linenm).info():
            break
        time.sleep(0.05)
    return Geom2D(survey, linenm).getdata()

def read_lines(hor):
    return {hor.linename(lineid): (hor.getz(lineid), *hor.getxy(lineid)) for lineid in hor.lineids()}

def test_Horizon2D_create(survey):
    assert survey.has2d == True
    names = Horizon2D.names(survey)
    assert 'pytest' not in names
    linenms = Geom2D.names(survey)[:2]
    geoms = {linenm: get_geometry(survey, linenm) for linenm in linenms}
    try:
#
# Whole first line, first half of the second line
        test = Horizon2D.create(survey, 'pytest')
        written = {}
        for idx, linenm in enumerate(linenms):
            trcnrs = geoms[linenm]['trc']
            if idx==1:
                trcnrs = trcnrs[:len(trcnrs)//2]
            written[linenm] = make_z(survey, trcnrs)
            test.put_z(linenm, written[linenm], trcnrs)
        del test
#
# Verify the saved data: lines are as long as their geometry, unwritten traces are undefined
        assert 'pytest' in Horizon2D.names(survey)
        test = Horizon2D(survey, 'pytest')
        assert test.info()['line_count'] == len(linenms)
        assert sorted(test.linenames()) == sorted(linenms)
        data = read_lines(test)
        for linenm, (z, x, y, trc) in data.items():
            geom = geoms[linenm]
            np.testing.assert_equal(trc, geom['trc'])
            np.testing.assert_allclose(x, geom['x'])
            np.testing.assert_allclose(y, geom['y'])
            expected = np.full(len(trc), np.nan, dtype=np.float32)
            expected[:len(written[linenm])] = written[linenm]
# Z is stored per line as a 16 bit index in the line's Z range
            np.testing.assert_allclose(z, expected, atol=(np.nanmax(z)-np.nanmin(z))/65534)
#
# overwrite=False and the horizon exists: nothing is written
        with pytest.raises(TypeError, match='pytest already exists and overwrite is disabled'):
            Horizon2D.create(survey, 'pytest')
        assert Horizon2D(survey, 'pytest').info()['line_count'] == len(linenms)
#
# Refused before the horizon is changed
        test = Horizon2D.create(survey, 'pytest', True)
        linenm = linenms[0]
        z, x, y, trc = data[linenm]
        test.put_z(linenm, z, trc)
        with pytest.raises(ValueError, match='no 2D line geometry exists for: nosuchline'):
            test.put_z('nosuchline', z, trc)
        badtrc = trc.copy()
        badtrc[1] = trc[-1] + 100000
        with pytest.raises(ValueError, match='is not on line'):
            test.put_z(linenm, z+1, badtrc)
        with pytest.raises(ValueError, match='no z values'):
            test.put_z(linenm, [], [])
        with pytest.raises(ValueError, match='incompatible'):
            test.put_z(linenm, z[:-1], trc)
        with pytest.raises(ValueError, match='read only'):
            Horizon2D(survey, 'pytest').put_z(linenm, z+1, trc)
        del test
#
# overwrite=True replaced the horizon by the read values of one line, unchanged
        test = Horizon2D(survey, 'pytest')
        newdata = read_lines(test)
        assert list(newdata) == [linenm]
        for new, old in zip(newdata[linenm], data[linenm]):
            np.testing.assert_equal(new, old)
    finally:
        Horizon2D.delete(survey, ['pytest'])

    assert Horizon2D.names(survey) == names
