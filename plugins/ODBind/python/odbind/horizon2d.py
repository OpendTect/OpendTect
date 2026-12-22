import numpy as np
import ctypes as ct
from odbind import wrap_function, LIBODB, makestrlist, NumpyAllocator, pyjsonstr, pystr, pystrlist, stringset_del 
from odbind.survey import Survey, _SurveyObject


class Horizon2D(_SurveyObject):
    """
    A class for an OpendTect 2D horizon
    """

    @classmethod
    def _initbindings(clss, bindnm):
        clss._initbasebindings(bindnm)
        clss._attribnames = wrap_function(LIBODB, f'{bindnm}_attribnames', ct.c_void_p, [ct.c_void_p])
        clss._linecount = wrap_function(LIBODB, f'{bindnm}_linecount', ct.c_int, [ct.c_void_p])
        clss._lineids = wrap_function(LIBODB, f'{bindnm}_lineids', None, [ct.c_void_p, ct.c_int, ct.POINTER(ct.c_int)])
        clss._linename = wrap_function(LIBODB, f'{bindnm}_linename', ct.POINTER(ct.c_char_p), [ct.c_void_p, ct.c_int])
        clss._linenames = wrap_function(LIBODB, f'{bindnm}_linenames', ct.c_void_p, [ct.c_void_p])
        clss._getz = wrap_function(LIBODB, f'{bindnm}_getz', ct.c_void_p, [ct.c_void_p, NumpyAllocator.CFUNCTYPE, ct.c_int])
        clss._getxy = wrap_function(LIBODB, f'{bindnm}_getxy', ct.c_void_p, [ct.c_void_p, NumpyAllocator.CFUNCTYPE, ct.c_int])
        clss._newout = wrap_function(LIBODB, f'{bindnm}_newout_v2', ct.c_void_p, [ct.c_void_p, ct.c_char_p, ct.c_bool])
        putzargs = [ct.c_void_p, ct.c_char_p,
                    np.ctypeslib.ndpointer(dtype=np.float32, ndim=1, flags="C_CONTIGUOUS"),
                    np.ctypeslib.ndpointer(dtype=np.int32, ndim=1, flags="C_CONTIGUOUS"),
                    ct.c_int
                    ]
        clss._putz = wrap_function(LIBODB, f'{bindnm}_putz', None, putzargs)

    @classmethod
    def create(clss, survey: Survey, name: str, overwrite: bool=False):
        """Create a new OpendTect 2D horizon object

        The horizon has no lines until Z values are written with put_z.

        Parameters
        ----------
        survey : Survey
            An OpendTect survey object
        name : str
            OpendTect 2D horizon name
        overwrite : bool=False
            Flag to indicate if the new horizon can replace an existing horizon of the same name

        Returns
        -------
        A Horizon2D object

        """

        newhor = clss.__new__(clss)
        newhor._survey = survey
        newhor._handle = clss._newout(survey._handle, name.encode(), overwrite)
        if not newhor._handle or not survey.isok:
            raise TypeError(survey.errmsg)
        elif not newhor.isok:
            raise TypeError(newhor.errmsg)

        return newhor

    def __enter__(self):
        return self

    def __exit__(self, type, value, traceback):
        pass


    @property
    def attribnames(self) ->list[str]:
        """list[str]: Names of attributes attached to this 2D horizon (readonly)"""
        return pystrlist(self._attribnames(self._handle))

    def lineids(self) ->list[int]:
        """ Return the OpendTect line indices of 2D lines in this 2D horizon.

        Returns
        -------
        list[int]

        """

        ids = (ct.c_int * self._linecount(self._handle))()
        self._lineids(self._handle, len(ids), ids)
        return ids[:]

    def linename(self, lineid) ->str:
        """ Return the line name of the 2D line with the given lineid.

        Returns
        -------
        str

        """

        return pystr(self._linename(self._handle, lineid))

    def linenames(self) ->list[str]:
        """ Return the line names of 2D lines in this 2D horizon.

        Returns
        -------
        list[str]

        """

        return pystrlist(self._linenames(self._handle))

    def getz(self, lineid):
        """Get the 2 horizon Z values for the given lineid as a Numpy array

        Returns
        -------
        Numpy 1D array with the horizon Z values for the given lineid

        """

        allocator = NumpyAllocator()
        self._getz(self._handle, allocator.cfunc, lineid)
        if not self.isok:
            raise ValueError(self.errmsg)

        return allocator.allocated_arrays[0]
     
    def getxy(self, lineid):
        """Get the 2D horizon X,Y and trace number values for the given lineid as Numpy arrays

        Returns
        -------
        Tuple of Numpy 1D arrays with the horizon X, Y, trace number values for the given lineid

        """

        allocator = NumpyAllocator()
        self._getxy(self._handle, allocator.cfunc, lineid)
        if not self.isok:
            raise ValueError(self.errmsg)

        return (allocator.allocated_arrays[:3])

    def put_z(self, linenm: str, data, trcnrs):
        """Save the 2D horizon Z values for the given 2D line

        Z is in the unit getz returns (ms in a time survey) and NaN is stored as undefined.
        The line is added to the horizon if it is not in it yet, otherwise only the
        given traces change.

        Parameters
        ----------
        linenm : str
            Name of an existing 2D line in the survey
        data : numpy.ndarray
            Horizon Z values, a 1D array
        trcnrs : numpy.ndarray
            Trace numbers of the Z values, a 1D array of the same size
        """

        npdata = np.ascontiguousarray(data, dtype=np.float32)
        nptrcnrs = np.ascontiguousarray(trcnrs, dtype=np.int32)
        if npdata.shape!=nptrcnrs.shape:
            raise ValueError(f'data shape {npdata.shape} and trace numbers shape {nptrcnrs.shape} are incompatible.')

        self._putz(self._handle, linenm.encode(), npdata, nptrcnrs, nptrcnrs.size)
        if not self.isok:
            raise ValueError(self.errmsg)

    def get_xarray(self, lineid):
        """Get the 2D horizon Z values for the given lineid as an XArray DataArray

        Returns
        -------
        XArray DataArray with the horizon Z values for the given lineid and trace numbers and X/Y coordinates

        """

        from xarray import DataArray
        name = self.info()['name']
        xy = self.getxy(lineid)
        z = self.getz(lineid)
        si = self._survey.info()
        dims = ['trc']
        xyattrs = { 'units': si['xyunit']}
        coords =    {
                        'lineid': lineid,
                        'trc': xy[2],
                        'linename': self.linename(lineid),
                        'x': DataArray(xy[0], dims=dims, attrs=xyattrs),
                        'y': DataArray(xy[1], dims=dims, attrs=xyattrs)
                    }
        descname = name + ':' + coords['linename']
        attribs =   {
                        'description': descname,
                        'units': si['zunit'],
                        'crs': si['crs']
                    }
        return DataArray(z, coords=coords, dims=dims, name=descname, attrs=attribs)



Horizon2D._initbindings('horizon2d')

 
