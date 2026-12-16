import numpy as np
import ctypes as ct
from collections import namedtuple
from collections.abc import Sequence
from enum import Enum
from odbind import wrap_function, LIBODB, makestrlist, NumpyAllocator, pyjsonstr, pystr, pystrlist, stringset_del, unpack_slice, is_none_slice 
from odbind.survey import Survey, _SurveyObject

class FaultStickSet(_SurveyObject):
    """
    A class for an OpendTect FaultStickSet
    """

    @classmethod
    def _initbindings(clss, bindnm):
        clss._initbasebindings(bindnm)
        clss._getstick = wrap_function(LIBODB, f'{bindnm}_getstick', None, [ct.c_void_p, ct.c_int, NumpyAllocator.CFUNCTYPE])
        clss._getstickcount = wrap_function(LIBODB, f'{bindnm}_stickcount', ct.c_int, [ct.c_void_p])
        newoutargs = [  ct.c_void_p, ct.c_char_p,
                        np.ctypeslib.ndpointer(dtype=np.float64, ndim=1, flags="C_CONTIGUOUS"),
                        np.ctypeslib.ndpointer(dtype=np.float64, ndim=1, flags="C_CONTIGUOUS"),
                        np.ctypeslib.ndpointer(dtype=np.float64, ndim=1, flags="C_CONTIGUOUS"),
                        np.ctypeslib.ndpointer(dtype=np.int32, ndim=1, flags="C_CONTIGUOUS"),
                        ct.c_int, ct.c_bool
                    ]
        clss._newout = wrap_function(LIBODB, f'{bindnm}_newout', ct.c_void_p, newoutargs)

    @classmethod
    def create(clss, survey: Survey, name: str, sticks: list[dict], overwrite: bool=False):
        """Create a new OpendTect FaultStickSet from a list of fault sticks

        Each stick is a dict with 'x', 'y' and 'z' arrays of the same size, the shape getstick() returns,
        so a stickset is copied with FaultStickSet.create(survey, name, [fss[i] for i in range(len(fss))]).
        Z is in user units, the unit getstick() returns: two-way time in milliseconds in a time survey, depth
        in the survey's depth unit in a depth survey. All sticks are written as 3D fault sticks.

        Parameters
        ----------
        survey : Survey
            An OpendTect survey object
        name : str
            OpendTect FaultStickSet name
        sticks : list[dict]
            The fault sticks, each a dict with 1D 'x', 'y' and 'z' arrays of at least one point
        overwrite : bool=False
            Flag to indicate if the new stickset can replace an existing stickset of the same name

        Returns
        -------
        A FaultStickSet object with the written sticks

        """

        sizes = []
        for stick in sticks:
            if not np.size(stick['x'])==np.size(stick['y'])==np.size(stick['z']):
                raise TypeError("x, y and z of a fault stick must be the same size")
            sizes.append(np.size(stick['x']))

        def flat(key):
            return np.ascontiguousarray(np.concatenate([np.ravel(stick[key]) for stick in sticks] or [[]]),
                                        dtype=np.float64)

        newfss = clss.__new__(clss)
        newfss._survey = survey
        newfss._handle = clss._newout(survey._handle, name.encode(), flat('x'), flat('y'), flat('z'),
                                      np.array(sizes, dtype=np.int32), len(sizes), overwrite)
        if not newfss._handle or not survey.isok:
            raise TypeError(survey.errmsg)
        elif not newfss.isok:
            raise TypeError(newfss.errmsg)

        return newfss

    def __enter__(self):
        return self

    def __exit__(self, type, value, traceback):
        pass

    def __init__(self, survey: Survey, name: str):
        """Initialise an OpendTect FaultStickSet

        Parameters
        ----------
        survey : Survey
            an OpendTect survey object
        name : str
            an OpendTect FaultStickSet name

        """
        super(FaultStickSet, self).__init__(survey, name)

    def __len__(self):
        """Number of fault sticks in fault stickset"""
        return self._getstickcount(self._handle)

    def __getitem__(self, idx):
        """[number] return the fault stick for given index.

        [number] returns a single fault stick,.
        
        """
        if isinstance(idx, int):
            idx = self.wrapindex(idx)
            return self.getstick(idx) 
        else:
            raise TypeError('index should be an int')

    def getstick(self, idx):
        allocator = NumpyAllocator()
        self._getstick(self._handle, idx, allocator.cfunc)
        if not self.isok:
            raise ValueError(self.errmsg)
        info =  {
                    'x': allocator.allocated_arrays[0],
                    'y': allocator.allocated_arrays[1],
                    'z': allocator.allocated_arrays[2],
                }
        return info



FaultStickSet._initbindings('faultstickset')

