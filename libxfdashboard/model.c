/*
 * model: A simple and generic data model holding one value per row
 *
 * Copyright 2012-2022 Stephan Haller <nomad@froevel.de>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 *
 */

/**
 * SECTION:model
 * @short_description: A simple and generic data model holding one value per row
 * @include: libxfdashboard/libxfdashboard.h
 *
 * The #XfdashboardModel is a simple and generic purpose data model holding one
 * value per row. It can be used to implement a model-view-controller
 * architectural pattern in xfdashboard. Therefore it provides filtering and
 * sorting features. Internally the data are stored in a #GSequence.
 *
 * This data model only stores the pointer to the items managed by this model.
 * If #GObject's are used to store in this model, no reference is taken or
 * released. It is up to the callee to take a reference before it is added to
 * the model and to set a data free'ing function, releasing the reference on the
 * object, when the model is created with xfdashboard_model_new_with_free_data()
 * or by setting the property XfdashboardModel:free-data-callback. This callback
 * function is called each time an item is replace at the model or removed.
 *
 * A new model instance should be created with the xfdashboard_model_new() or
 * xfdashboard_model_new_with_free_data() functions. To add items to the model
 * use xfdashboard_model_append(), xfdashboard_model_prepend() and
 * xfdashboard_model_insert(). To replace items at an exisiting row use
 * xfdashboard_model_set() and to remove an item use xfdashboard_model_remove().
 *
 * To operate on all items in the model, use xfdashboard_model_foreach(). It
 * will a user-specified function on each item in the model.
 *
 * Items can be sorted by setting a sort function with
 * xfdashboard_model_set_sort(). To check if items are sorted, use
 * xfdashboard_model_is_sorted().
 *
 * Items can be filtered by setting a filtering function with
 * xfdashboard_model_set_filter(). To check if a filter is set, use
 * xfdashboard_model_is_filtered().
 *
 * A #XfdashboardModel can also be accessed through "iterators", represented by
 * a #XfdashboardModelIter. An iterator represents a row in the model.
 *
 * The function xfdashboard_model_iter_get() is used with an iterator to access
 * the item that the iterator represents. Use xfdashboard_model_iter_set() to
 * set the item at the row the iterator represent and to remove an item at the
 * row the iterator represents, use xfdashboard_model_iter_remove(). The
 * iterator keep stable and valid across most operations but not if an item
 * was removed.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/model.h>

#include <glib/gi18n-lib.h>


/* Define this class XfdashboardModel in GObject system */
struct _XfdashboardModelPrivate
{
	/* Instance related */
	GSequence					*data;
	GDestroyNotify				freeDataCallback;

	XfdashboardModelSortFunc	sortCallback;
	gpointer					sortUserData;
	GDestroyNotify				sortUserDataDestroyCallback;

	XfdashboardModelFilterFunc	filterCallback;
	gpointer					filterUserData;
	GDestroyNotify				filterUserDataDestroyCallback;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardModel,
							xfdashboard_model,
							G_TYPE_OBJECT);

/* Properties */
enum
{
	PROP_0,

	PROP_ROWS,
	PROP_SORT_SET,
	PROP_FILTER_SET,
	PROP_FREE_DATA_CALLBACK,

	PROP_LAST
};

static GParamSpec* XfdashboardModelProperties[PROP_LAST]={ 0, };

/* Signals */
enum
{
	SIGNAL_ROW_ADDED,
	SIGNAL_ROW_REMOVED,
	SIGNAL_ROW_CHANGED,
	SIGNAL_SORT_CHANGED,
	SIGNAL_FILTER_CHANGED,

	SIGNAL_LAST
};

static guint XfdashboardModelSignals[SIGNAL_LAST]={ 0, };


/* Define this class XfdashboardModelIter in GObject system */
struct _XfdashboardModelIterPrivate
{
	/* Instance related */
	XfdashboardModel			*model;
	GSequenceIter				*iter;
};

G_DEFINE_TYPE_WITH_PRIVATE(XfdashboardModelIter,
							xfdashboard_model_iter,
							G_TYPE_OBJECT);


/* IMPLEMENTATION: Private variables and methods of XfdashboardModelIter */

/* Checks for valid iterator for model */
G_GNUC_UNUSED static gboolean _xfdashboard_model_iter_is_valid(XfdashboardModelIter *self, gboolean inNeedsIter)
{
	XfdashboardModelIterPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL_ITER(self), FALSE);

	priv=self->priv;

	/* Check if model is set */
	if(!priv->model) return(FALSE);

	/* Check if an iterator is set when an iterator is needed */
	if(inNeedsIter && !priv->iter) return(FALSE);

	/* Check if an iterator is set and if it is then check if associated
	 * GSequence at iterator matches the one associated with the model.
	 * If an iterator is needed the check before ensures that in this check
	 * an iterator exists and the check will be performed.
	 */
	if(priv->iter)
	{
		if(g_sequence_iter_get_sequence(priv->iter)!=priv->model->priv->data) return(FALSE);
	}

	/* If we get here all tests are passed successfully and iterator is valid */
	return(TRUE);
}


/* IMPLEMENTATION: Private variables and methods of XfdashboardModelIter */

typedef struct _XfdashboardModelSortData			XfdashboardModelSortData;
struct _XfdashboardModelSortData
{
	XfdashboardModel			*model;
	XfdashboardModelIter		*leftIter;
	XfdashboardModelIter		*rightIter;
};

/* Checks if requested row is valid in this model */
G_GNUC_UNUSED static gboolean _xfdashboard_model_is_valid_row(XfdashboardModel *self, gint inRow)
{
	XfdashboardModelPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);

	priv=self->priv;

	/* Check if row is a positive number and smaller than the total numbers
	 * of rows in model's data.
	 */
	if(inRow<0 || inRow>=g_sequence_get_length(priv->data)) return(FALSE);

	/* If we get here the requested row is within model's data and valid */
	return(TRUE);
}

/* Internal callback function for sorting which creates iterators used for
 * user supplied callback function.
 */
static gint _xfdashboard_model_sort_internal(GSequenceIter *inLeft,
												GSequenceIter *inRight,
												gpointer inUserData)
{
	XfdashboardModelSortData		*sortData;
	XfdashboardModelPrivate			*priv;
	gint							result;

	g_return_val_if_fail(inLeft, 0);
	g_return_val_if_fail(inRight, 0);
	g_return_val_if_fail(inUserData, 0);

	sortData=(XfdashboardModelSortData*)inUserData;
	priv=sortData->model->priv;

	/* Update iterators to pass to user supplied sort callback function */
	sortData->leftIter->priv->iter=inLeft;
	sortData->rightIter->priv->iter=inRight;

	/* Call user supplied sort callback function and return its result */
	result=(priv->sortCallback)(sortData->leftIter,
								sortData->rightIter,
								priv->sortUserData);

	/* Return result of user supplied sort callback function */
	return(result);
}


/* IMPLEMENTATION: GObject of XfdashboardModel */

/* Dispose this object of type XfdashboardModel */
static void _xfdashboard_model_dispose(GObject *inObject)
{
	XfdashboardModel				*self=XFDASHBOARD_MODEL(inObject);
	XfdashboardModelPrivate			*priv=self->priv;

	/* Release our allocated variables */
	if(priv->sortUserData &&
		priv->sortUserDataDestroyCallback)
	{
		(priv->sortUserDataDestroyCallback)(priv->sortUserData);
	}
	priv->sortUserDataDestroyCallback=NULL;
	priv->sortUserData=NULL;
	priv->sortCallback=NULL;

	if(priv->filterUserData &&
		priv->filterUserDataDestroyCallback)
	{
		(priv->filterUserDataDestroyCallback)(priv->filterUserData);
	}
	priv->filterUserDataDestroyCallback=NULL;
	priv->filterUserData=NULL;
	priv->filterCallback=NULL;

	if(priv->data)
	{
		XfdashboardModelIter		*iter;
		gpointer					oldData;

		/* If model provides a function to free data, call it for each item */
		if(priv->freeDataCallback)
		{
			/* Create iterator used to iterate through all items in model's data
			 * and it is used when emitting signal.
			 */
			iter=xfdashboard_model_iter_new(self);
			iter->priv->iter=g_sequence_get_begin_iter(priv->data);

			/* Iterate through all items in model's data and remove them */
			while(!g_sequence_iter_is_end(iter->priv->iter))
			{
				/* Get data to free */
				oldData=g_sequence_get(iter->priv->iter);

				/* Call function to free data */
				(priv->freeDataCallback)(oldData);

				/* Move iterator to next item in model's data */
				iter->priv->iter=g_sequence_iter_next(iter->priv->iter);
			}

			/* Release allocated resources */
			if(iter) g_object_unref(iter);
		}

		/* Release allocated resources for sequence */
		g_sequence_free(priv->data);
		priv->data=NULL;
	}
	priv->freeDataCallback=NULL;

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_model_parent_class)->dispose(inObject);
}

/* Set properties of type XfdashboardModel */
static void _xfdashboard_model_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardModel				*self=XFDASHBOARD_MODEL(inObject);

	switch(inPropID)
	{
		case PROP_FREE_DATA_CALLBACK:
			self->priv->freeDataCallback=g_value_get_pointer(inValue);
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties of type XfdashboardModel */
static void _xfdashboard_model_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardModel				*self=XFDASHBOARD_MODEL(inObject);

	switch(inPropID)
	{
		case PROP_ROWS:
			g_value_set_int(outValue, xfdashboard_model_get_rows_count(self));
			break;

		case PROP_SORT_SET:
			g_value_set_boolean(outValue, xfdashboard_model_is_sorted(self));
			break;

		case PROP_FILTER_SET:
			g_value_set_boolean(outValue, xfdashboard_model_is_filtered(self));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization of type XfdashboardModel
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_model_class_init(XfdashboardModelClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_model_dispose;
	gobjectClass->set_property=_xfdashboard_model_set_property;
	gobjectClass->get_property=_xfdashboard_model_get_property;

	/* Define properties */
	/**
	 * XfdashboardModel:rows:
	 *
	 * Gets the number of rows this #XfdashboardModel instance contains
	 */
	XfdashboardModelProperties[PROP_ROWS]=
		g_param_spec_int("rows",
							"Rows",
							"The number of rows this model contains",
							0, G_MAXINT,
							0,
							G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardModel:sort-set:
	 *
	 * Retrieves whether this #XfdashboardModel instance is sorted or not.
	 * This property is set to %TRUE if a sort function has been set using
	 * xfdashboard_model_set_sort().
	 */
	XfdashboardModelProperties[PROP_SORT_SET]=
		g_param_spec_boolean("sort-set",
								"Sort set",
								"Whether a sorting function is set or not",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardModel:filter-set:
	 *
	 * Retrieves whether this #XfdashboardModel instance has a filter set. This
	 * property is set to %TRUE if a filter function has been set using
	 * xfdashboard_model_set_filter().
	 */
	XfdashboardModelProperties[PROP_FILTER_SET]=
		g_param_spec_boolean("filter-set",
								"Filter set",
								"Whether a filter is set or not",
								FALSE,
								G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardModel:free-data-callback:
	 *
	 * Sets the #GDestroyNotify callback function which is called to free data
	 * for each data being removed or overwritten in this #XfdashboardModel
	 * instance.
	 */
	XfdashboardModelProperties[PROP_FREE_DATA_CALLBACK]=
		g_param_spec_pointer("free-data-callback",
								"Free data callback",
								"Callback function to free data when removing or overwriting data in model",
								G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardModelProperties);

	/* Define signals */
	/**
	 * XfdashboardModel::row-added:
	 * @self: The #XfdashboardModel instance
	 * @inIter: A #XfdashboardModelIter
	 *
	 * The ::row-added signal is emitted when a new row was added to the model
	 * at @self and provides a #XfdashboardModelIter at @inIter which points to
	 * the new row.
	 */
	XfdashboardModelSignals[SIGNAL_ROW_ADDED]=
		g_signal_new("row-added",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardModelClass, row_added),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_MODEL_ITER);

	/**
	 * XfdashboardModel::row-removed:
	 * @self: The #XfdashboardModel instance
	 * @inIter: A #XfdashboardModelIter
	 *
	 * The ::row-removed signal is emitted when a row is going to be removed
	 * from the model at @self and provides a #XfdashboardModelIter at @inIter
	 * which points to the row which will be removed after this signal was
	 * handled.
	 */
	XfdashboardModelSignals[SIGNAL_ROW_REMOVED]=
		g_signal_new("row-removed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardModelClass, row_removed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_MODEL_ITER);

	/**
	 * XfdashboardModel::row-changed:
	 * @self: The #XfdashboardModel instance
	 * @inIter: A #XfdashboardModelIter
	 *
	 * The ::row-changed signal is emitted when a row was changed to the model
	 * at @self and provides a #XfdashboardModelIter at @inIter which points to
	 * the changed row.
	 */
	XfdashboardModelSignals[SIGNAL_ROW_CHANGED]=
		g_signal_new("row-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardModelClass, row_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__OBJECT,
						G_TYPE_NONE,
						1,
						XFDASHBOARD_TYPE_MODEL_ITER);

	/**
	 * XfdashboardModel::sort-changed:
	 * @self: The #XfdashboardModel instance
	 *
	 * The ::sort-changed signal is emitted whenever the sorting criteria at
	 * the model at @self has changed.
	 */
	XfdashboardModelSignals[SIGNAL_SORT_CHANGED]=
		g_signal_new("sort-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardModelClass, sort_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);

	/**
	 * XfdashboardModel::filter-changed:
	 * @self: The #XfdashboardModel instance
	 *
	 * The ::filter-changed signal is emitted whenever the filter criteria at
	 * the model at @self has changed.
	 */
	XfdashboardModelSignals[SIGNAL_FILTER_CHANGED]=
		g_signal_new("filter-changed",
						G_TYPE_FROM_CLASS(klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET(XfdashboardModelClass, filter_changed),
						NULL,
						NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE,
						0);
}

/* Object initialization of type XfdashboardModel
 * Create private structure and set up default values
 */
static void xfdashboard_model_init(XfdashboardModel *self)
{
	XfdashboardModelPrivate			*priv;

	priv=self->priv=xfdashboard_model_get_instance_private(self);

	/* Set up default values */
	priv->data=g_sequence_new(NULL);
	priv->freeDataCallback=NULL;

	priv->sortCallback=NULL;
	priv->sortUserData=NULL;
	priv->sortUserDataDestroyCallback=NULL;

	priv->filterCallback=NULL;
	priv->filterUserData=NULL;
	priv->filterUserDataDestroyCallback=NULL;
}


/* IMPLEMENTATION: GObject of XfdashboardModelIter */

/* Dispose this object of type XfdashboardModelIter */
static void _xfdashboard_model_iter_dispose(GObject *inObject)
{
	XfdashboardModelIter			*self=XFDASHBOARD_MODEL_ITER(inObject);
	XfdashboardModelIterPrivate		*priv=self->priv;

	/* Release our allocated variables */
	if(priv->model)
	{
		g_object_unref(priv->model);
		priv->model=NULL;
	}

	priv->iter=NULL;

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_model_iter_parent_class)->dispose(inObject);
}

/* Class initialization of type XfdashboardModelIter
 * Override functions in parent classes and define properties
 * and signals
 */
static void xfdashboard_model_iter_class_init(XfdashboardModelIterClass *klass)
{
	GObjectClass			*gobjectClass=G_OBJECT_CLASS(klass);

	/* Override functions */
	gobjectClass->dispose=_xfdashboard_model_iter_dispose;
}

/* Object initialization of type XfdashboardModelIter
 * Create private structure and set up default values
 */
static void xfdashboard_model_iter_init(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;

	priv=self->priv=xfdashboard_model_iter_get_instance_private(self);

	/* Set up default values */
	priv->model=NULL;
	priv->iter=NULL;
}


/* IMPLEMENTATION: Public API of XfdashboardModel */

/**
 * xfdashboard_model_new:
 *
 * Creates a new empty, unsorted and unfiltered #XfdashboardModel.
 *
 * Returns: (transfer full): The newly created #XfdashboardModel
 */
XfdashboardModel* xfdashboard_model_new(void)
{
	GObject		*model;

	model=g_object_new(XFDASHBOARD_TYPE_MODEL, NULL);
	if(!model) return(NULL);

	return(XFDASHBOARD_MODEL(model));
}

/**
 * xfdashboard_model_get_rows_count:
 * @self: A #XfdashboardModel
 *
 * Retrieves the number of rows the model at @self contains.
 *
 * Returns: the number of rows
 */
gint xfdashboard_model_get_rows_count(XfdashboardModel *self)
{
	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), 0);

	return(g_sequence_get_length(self->priv->data));
}

/**
 * xfdashboard_model_get:
 * @self: A #XfdashboardModel
 * @inRow: The row
 *
 * Retrieves the item from the requested row at @inRow from the model at @self.
 *
 * Returns: Pointer to item from requested row
 */
gpointer xfdashboard_model_get(XfdashboardModel *self, gint inRow)
{
	XfdashboardModelPrivate			*priv;
	GSequenceIter					*iter;
	gpointer						item;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), NULL);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(self, inRow), NULL);

	priv=self->priv;
	item=NULL;

	/* Get iterator at requested row */
	iter=g_sequence_get_iter_at_pos(priv->data, inRow);
	if(iter)
	{
		/* Get item from iterator */
		item=g_sequence_get(iter);
	}

	/* Return item found */
	return(item);
}

/**
 * xfdashboard_model_append:
 * @self: A #XfdashboardModel
 * @inData: The item to store
 * @outIter: (out) (nullable) A #XfdashboardModelIter iterator to new row added
 *
 * Adds the item at @inData to end of model's data of model at @self. If @outIter
 * is not %NULL, a #XfdashboardModelIter will be stored at @outIter pointing to
 * the new row added. The callee is responsible to release the reference on the
 * iterator with g_object_unref().
 *
 * Returns: %TRUE if new row with item could be added to model's data or %FALSE
 *   if it failed.
 */
gboolean xfdashboard_model_append(XfdashboardModel *self,
									gpointer inData,
									XfdashboardModelIter **outIter)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	GSequenceIter					*seqIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(outIter==NULL || *outIter==NULL, FALSE);

	priv=self->priv;

	/* Append data to model's data */
	seqIter=g_sequence_append(priv->data, inData);

	/* Create iterator for returned sequence iterator */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=seqIter;

	/* Emit signal */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_ADDED], 0, iter);

	/* Store iterator if callee requested it */
	if(outIter) *outIter=XFDASHBOARD_MODEL_ITER(g_object_ref(iter));

	/* Release allocated resources */
	if(iter) g_object_unref(iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_prepend:
 * @self: A #XfdashboardModel
 * @inData: The item to store
 * @outIter: (out) (nullable) A #XfdashboardModelIter iterator to new row added
 *
 * Adds the item at @inData to begin of model's data of model at @self. If @outIter
 * is not %NULL, a #XfdashboardModelIter will be stored at @outIter pointing to
 * the new row added. The callee is responsible to release the reference on the
 * iterator with g_object_unref().
 *
 * Returns: %TRUE if new row with item could be added to model's data or %FALSE
 *   if it failed.
 */
gboolean xfdashboard_model_prepend(XfdashboardModel *self,
									gpointer inData,
									XfdashboardModelIter **outIter)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	GSequenceIter					*seqIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(outIter==NULL || *outIter==NULL, FALSE);

	priv=self->priv;

	/* Append data to model's data */
	seqIter=g_sequence_prepend(priv->data, inData);

	/* Create iterator for returned sequence iterator */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=seqIter;

	/* Emit signal */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_ADDED], 0, iter);

	/* Store iterator if callee requested it */
	if(outIter) *outIter=XFDASHBOARD_MODEL_ITER(g_object_ref(iter));

	/* Release allocated resources */
	if(iter) g_object_unref(iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_insert:
 * @self: A #XfdashboardModel
 * @inRow: The row to insert item
 * @inData: The item to store
 * @outIter: (out) (nullable) A #XfdashboardModelIter iterator to new row added
 *
 * Inserts the item at @inData at the requested row at @inRow, i.e. before the
 * item at requested row, of model at @self. If @outIter is not %NULL, a
 * #XfdashboardModelIter will be stored at @outIter pointing to the new row
 * added. The callee is responsible to release the reference on the iterator
 * with g_object_unref().
 *
 * Returns: %TRUE if new row with item could be added to model's data or %FALSE
 *   if it failed.
 */
gboolean xfdashboard_model_insert(XfdashboardModel *self,
									gint inRow,
									gpointer inData,
									XfdashboardModelIter **outIter)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	GSequenceIter					*seqIter;
	GSequenceIter					*insertIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(self, inRow), FALSE);
	g_return_val_if_fail(outIter==NULL || *outIter==NULL, FALSE);

	priv=self->priv;

	/* Create sequence iterator where to insert new data at */
	insertIter=g_sequence_get_iter_at_pos(priv->data, inRow);

	/* Insert data at "insert iterator" at model's data */
	seqIter=g_sequence_insert_before(insertIter, inData);

	/* Create iterator for returned sequence iterator */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=seqIter;

	/* Emit signal */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_ADDED], 0, iter);

	/* Store iterator if callee requested it */
	if(outIter) *outIter=XFDASHBOARD_MODEL_ITER(g_object_ref(iter));

	/* Release allocated resources */
	if(iter) g_object_unref(iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_set:
 * @self: A #XfdashboardModel
 * @inRow: The row to store item
 * @inData: The item to store
 * @outIter: (out) (nullable) A #XfdashboardModelIter iterator to new row added
 *
 * Sets or replaces the item at the requested row at @inRow of model at @self
 * with the item at @inData. If @outIter is not %NULL, a #XfdashboardModelIter
 * will be stored at @outIter pointing to the row changed. The callee is
 * responsible to release the reference on the iterator with g_object_unref().
 *
 * If a callback function to free data was set when model was created with
 * xfdashboard_model_new_with_free_data() or by setting the property
 * XfdashboardModel:free-data-callback, it is called with the item at the row
 * before it is changed.
 *
 * Returns: %TRUE if row was changed or %FALSE if it failed.
 */
gboolean xfdashboard_model_set(XfdashboardModel *self,
								gint inRow,
								gpointer inData,
								XfdashboardModelIter **outIter)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	GSequenceIter					*seqIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(self, inRow), FALSE);

	priv=self->priv;

	/* Create sequence iterator to row which is set */
	seqIter=g_sequence_get_iter_at_pos(priv->data, inRow);

	/* If a function is provided to free data on removal then call it now */
	if(priv->freeDataCallback)
	{
		gpointer					oldData;

		/* Get data to remove */
		oldData=g_sequence_get(seqIter);

		/* Call function to free data */
		(priv->freeDataCallback)(oldData);
	}

	/* Set new data at iterator */
	g_sequence_set(seqIter, inData);

	/* Create iterator for returned sequence iterator */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=seqIter;

	/* Emit signal */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_CHANGED], 0, iter);

	/* Store iterator if callee requested it */
	if(outIter) *outIter=XFDASHBOARD_MODEL_ITER(g_object_ref(iter));

	/* Release allocated resources */
	if(iter) g_object_unref(iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_remove:
 * @self: A #XfdashboardModel
 * @inRow: The row to remove
 *
 * Remove the item at the requested row at @inRow from model at @self.
 *
 * If a callback function to free data was set when model was created with
 * xfdashboard_model_new_with_free_data() or by setting the property
 * XfdashboardModel:free-data-callback, it is called with the item at the row
 * before it is removed.
 *
 * Returns: %TRUE if row was remvoed or %FALSE if it failed.
 */
gboolean xfdashboard_model_remove(XfdashboardModel *self, gint inRow)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	GSequenceIter					*seqIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(self, inRow), FALSE);

	priv=self->priv;

	/* Create sequence iterator to row which is to remove */
	seqIter=g_sequence_get_iter_at_pos(priv->data, inRow);

	/* Create iterator for returned sequence iterator */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=seqIter;

	/* Emit signal before removal to give signal handlers a changed
	 * to access the data at iterator a last time.
	 */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_REMOVED], 0, iter);

	/* If a function is provided to free data on removal then call it now */
	if(priv->freeDataCallback)
	{
		gpointer					oldData;

		/* Get data to remove */
		oldData=g_sequence_get(seqIter);

		/* Call function to free data */
		(priv->freeDataCallback)(oldData);
	}

	/* Remove data from model's data */
	g_sequence_remove(seqIter);

	/* Release allocated resources */
	if(iter) g_object_unref(iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_remove_all:
 * @self: A #XfdashboardModel
 *
 * Removes all items from model at @self.
 *
 * If a callback function to free data was set when model was created with
 * xfdashboard_model_new_with_free_data() or by setting the property
 * XfdashboardModel:free-data-callback, it is called for each item before it
 * is removed.
 */
void xfdashboard_model_remove_all(XfdashboardModel *self)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;

	g_return_if_fail(XFDASHBOARD_IS_MODEL(self));

	priv=self->priv;

	/* Create iterator used to iterate through all items in model's data
	 * and it is used when emitting signal.
	 */
	iter=xfdashboard_model_iter_new(self);
	iter->priv->iter=g_sequence_get_begin_iter(priv->data);

	/* Iterate through all items in model's data, emit signal for each item
	 * being remove and remove them finally. If model provides a function to
	 * free data call it with the item to remove.
	 */
	while(!g_sequence_iter_is_end(iter->priv->iter))
	{
		/* Emit signal before removal to give signal handlers a changed
		 * to access the data at iterator a last time.
		 */
		g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_REMOVED], 0, iter);

		/* If a function is provided to free data on removal then call it now */
		if(priv->freeDataCallback)
		{
			gpointer					oldData;

			/* Get data to remove */
			oldData=g_sequence_get(iter->priv->iter);

			/* Call function to free data */
			(priv->freeDataCallback)(oldData);
		}

		/* Remove data from model's data */
		g_sequence_remove(iter->priv->iter);

		/* Move iterator to next item in model's data */
		iter->priv->iter=g_sequence_iter_next(iter->priv->iter);
	}

	/* Release allocated resources */
	if(iter) g_object_unref(iter);
}

/**
 * xfdashboard_model_foreach:
 * @self: A #XfdashboardModel
 * @inForeachCallback: (scope call): A #XfdashboardModelForeachFunc
 * @inUserData: The user data to pass to @inForeachCallback
 *
 * Iterate through all items of model at @self and calls @inForeachCallback for
 * each item and passes also @inUserData.
 */
void xfdashboard_model_foreach(XfdashboardModel *self,
								XfdashboardModelForeachFunc inForeachCallback,
								gpointer inUserData)
{
	XfdashboardModelIter			*iter;
	gpointer						item;

	g_return_if_fail(XFDASHBOARD_IS_MODEL(self));
	g_return_if_fail(inForeachCallback);

	/* Iterate through all items in model's data */
	/* Call user supplied callback function */
	iter=xfdashboard_model_iter_new(self);
	while(xfdashboard_model_iter_next(iter))
	{
		/* Get item at position the iterator points to */
		item=xfdashboard_model_iter_get(iter);

		/* Call user supplied callback function */
		(inForeachCallback)(iter, item, inUserData);
	}

	/* Release allocated resources */
	if(iter) g_object_unref(iter);
}

/**
 * xfdashboard_model_is_sorted:
 * @self: A #XfdashboardModel
 *
 * Returns whether the model at @self is sorted which was set using
 * xfdashboard_model_set_sort().
 *
 * Returns: %TRUE if the model is sorted or %FALSE if not
 */
gboolean xfdashboard_model_is_sorted(XfdashboardModel *self)
{
	XfdashboardModelPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);

	priv=self->priv;

	/* If a sort function is set then return TRUE ... */
	if(priv->sortCallback) return(TRUE);

	/* ... otherwise FALSE */
	return(FALSE);
}

/**
 * xfdashboard_model_set_sort:
 * @self: A #XfdashboardModel
 * @inSortCallback: (allow-none): A #XfdashboardModelSortFunc or %NULL
 * @inUserData: The user data to pass to @inSortCallback or %NULL
 * @inUserDataDestroyCallback: The destroy notifier of @inUserData or %NULL
 *
 * Sorts the items of model at @self using the sort function at @inSortCallback.
 * The sort function with be called with the user data as provided at
 * @inUserData. If this sort function will be replace in future use, the
 * provided user data at @inUserData will be freed by calling the providing
 * destroy function at @inUserDataDestroyCallback.
 */
void xfdashboard_model_set_sort(XfdashboardModel *self,
								XfdashboardModelSortFunc inSortCallback,
								gpointer inUserData,
								GDestroyNotify inUserDataDestroyCallback)
{
	XfdashboardModelPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_MODEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->sortCallback!=inSortCallback ||
		priv->sortUserData!=inUserData ||
		priv->sortUserDataDestroyCallback!=inUserDataDestroyCallback)
	{
		gboolean				oldSortIsSet;
		gboolean				newSortIsSet;

		/* Get old "sort-set" value. It is used later to determine if this
		 * property has changed also.
		 */
		oldSortIsSet=xfdashboard_model_is_sorted(self);

		/* Release old values */
		if(priv->sortUserData &&
			priv->sortUserDataDestroyCallback)
		{
			(priv->sortUserDataDestroyCallback)(priv->sortUserData);
		}
		priv->sortUserDataDestroyCallback=NULL;
		priv->sortUserData=NULL;
		priv->sortCallback=NULL;

		/* Set value */
		priv->sortCallback=inSortCallback;
		priv->sortUserData=inUserData;
		priv->sortUserDataDestroyCallback=inUserDataDestroyCallback;

		/* Get new "sort-set" value to determine if this property has
		 * changed also.
		 */
		newSortIsSet=xfdashboard_model_is_sorted(self);

		/* Sort model if sort function is set */
		if(newSortIsSet) xfdashboard_model_resort(self);

		/* Notify about change of 'sort-set' if changed and after model
		 * was sorted.
		 */
		if(oldSortIsSet!=newSortIsSet)
		{
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardModelProperties[PROP_SORT_SET]);
		}

		/* Emit signal that sorting has changed */
		g_signal_emit(self, XfdashboardModelSignals[SIGNAL_SORT_CHANGED], 0);
	}
}

/**
 * xfdashboard_model_resort:
 * @self: A #XfdashboardModel
 *
 * Resort all items of model at @self with the current sorting function set.
 */
void xfdashboard_model_resort(XfdashboardModel *self)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelSortData		sortData;

	g_return_if_fail(XFDASHBOARD_IS_MODEL(self));

	priv=self->priv;

	/* If no sort function is set return immediately because this model
	 * cannot be sorted without a sort function.
	 */
	if(!priv->sortCallback) return;

	/* Set up sort data which wraps all needed information into a structure.
	 * The interators are pre-initialized and updated in internal sort function
	 * which is passed to GSequence's sort function. This internal callback
	 * only updates the existing iterators to reduce creation and destructions
	 * of these iterator. This can be done because the model does not change
	 * while sorting.
	 */
	sortData.model=XFDASHBOARD_MODEL(g_object_ref(self));
	sortData.leftIter=xfdashboard_model_iter_new(self);
	sortData.rightIter=xfdashboard_model_iter_new(self);

	/* Sort this model again by using internal sorting function which
	 * calls user's sort function with adjusted parameters.
	 */
	g_sequence_sort_iter(priv->data, _xfdashboard_model_sort_internal, &sortData);

	/* Release allocated resources */
	if(sortData.model) g_object_unref(sortData.model);
	if(sortData.leftIter) g_object_unref(sortData.leftIter);
	if(sortData.rightIter) g_object_unref(sortData.rightIter);
}

/**
 * xfdashboard_model_is_filtered:
 * @self: A #XfdashboardModel
 *
 * Returns whether the model at @self has a filter in place which was set using
 * xfdashboard_model_set_filter()
 *
 * Returns: %TRUE if the model is filtered or %FALSE if not
 */
gboolean xfdashboard_model_is_filtered(XfdashboardModel *self)
{
	XfdashboardModelPrivate			*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);

	priv=self->priv;

	/* If a filter function is set then return TRUE ... */
	if(priv->filterCallback) return(TRUE);

	/* ... otherwise FALSE */
	return(FALSE);
}

/**
 * xfdashboard_model_set_filter:
 * @self: A #XfdashboardModel
 * @inFilterCallback: (allow-none): A #XfdashboardModelFilterFunc or %NULL
 * @inUserData: The user data to pass to @inFilterCallback or %NULL
 * @inUserDataDestroyCallback: The destroy notifier of @inUserData or %NULL
 *
 * Filters the model at @self using the filtering function at @inFilterCallback.
 * The filtering function with be called with the user data as provided at
 * @inUserData. If this filtering function will be replace in future use, the
 * provided user data at @inUserData will be freed by calling the providing
 * destroy function at @inUserDataDestroyCallback.
 */
void xfdashboard_model_set_filter(XfdashboardModel *self,
									XfdashboardModelFilterFunc inFilterCallback,
									gpointer inUserData,
									GDestroyNotify inUserDataDestroyCallback)
{
	XfdashboardModelPrivate			*priv;

	g_return_if_fail(XFDASHBOARD_IS_MODEL(self));

	priv=self->priv;

	/* Set value if changed */
	if(priv->filterCallback!=inFilterCallback ||
		priv->filterUserData!=inUserData ||
		priv->filterUserDataDestroyCallback!=inUserDataDestroyCallback)
	{
		gboolean				oldFilterIsSet;
		gboolean				newFilterIsSet;

		/* Get old "filter-set" value. It is used later to determine if this
		 * property has changed also.
		 */
		oldFilterIsSet=xfdashboard_model_is_filtered(self);

		/* Release old values */
		if(priv->filterUserData &&
			priv->filterUserDataDestroyCallback)
		{
			(priv->filterUserDataDestroyCallback)(priv->filterUserData);
		}
		priv->filterUserDataDestroyCallback=NULL;
		priv->filterUserData=NULL;
		priv->filterCallback=NULL;

		/* Set value */
		priv->filterCallback=inFilterCallback;
		priv->filterUserData=inUserData;
		priv->filterUserDataDestroyCallback=inUserDataDestroyCallback;

		/* Get new "sort-set" value to determine if this property has
		 * changed also.
		 */
		newFilterIsSet=xfdashboard_model_is_filtered(self);

		/* Notify about change of 'sort-set' if changed and after model
		 * was sorted.
		 */
		if(oldFilterIsSet!=newFilterIsSet)
		{
			g_object_notify_by_pspec(G_OBJECT(self), XfdashboardModelProperties[PROP_FILTER_SET]);
		}

		/* Emit signal that filter has changed */
		g_signal_emit(self, XfdashboardModelSignals[SIGNAL_FILTER_CHANGED], 0);
	}
}

/**
 * xfdashboard_model_filter_row:
 * @self: A #XfdashboardModel
 * @inRow: The row to check for filter
 *
 * Checks whether the item at requested row at @inRow of model at @self should
 * be filtered or not using the current filtering function set.
 *
 * Returns: %TRUE if the row should be displayed, %FALSE otherwise
 */
gboolean xfdashboard_model_filter_row(XfdashboardModel *self, gint inRow)
{
	XfdashboardModelPrivate			*priv;
	XfdashboardModelIter			*iter;
	gboolean						isVisible;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(self), FALSE);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(self, inRow), FALSE);

	priv=self->priv;
	isVisible=TRUE;

	/* Call user supplied filter callback function to determine if this
	 * row should be filtered or not but only if filter function is set.
	 */
	if(priv->filterCallback)
	{
		/* Create iterator */
		iter=xfdashboard_model_iter_new_for_row(self, inRow);

		/* Determine if row is filtered */
		isVisible=(priv->filterCallback)(iter, priv->filterUserData);

		/* Release allocated resources */
		if(iter) g_object_unref(iter);
	}

	/* Return filter status */
	return(isVisible);
}


/* IMPLEMENTATION: Public API of XfdashboardModelIter */

/**
 * xfdashboard_model_iter_new:
 * @inModel: A #XfdashboardMode
 *
 * Create a new iterator for model at @inModel and pointing to the first row.
 *
 * Returns: (transfer full): A newly created #XfdashboardModelIter
 */
XfdashboardModelIter* xfdashboard_model_iter_new(XfdashboardModel *inModel)
{
	XfdashboardModelIter			*iter;
	XfdashboardModelPrivate			*modelPriv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(inModel), NULL);

	modelPriv=inModel->priv;

	/* Create iterator */
	iter=XFDASHBOARD_MODEL_ITER(g_object_new(XFDASHBOARD_TYPE_MODEL_ITER, NULL));

	/* Set up iterator */
	iter->priv->model=XFDASHBOARD_MODEL(g_object_ref(inModel));
	iter->priv->iter=g_sequence_get_begin_iter(modelPriv->data);

	/* Return newly created iterator */
	return(iter);
}

/**
 * xfdashboard_model_iter_new:
 * @inModel: A #XfdashboardMode
 * @inRow: The row to point to
 *
 * Create a new iterator for model at @inModel and pointing to the requested row
 * at @inRow.
 *
 * Returns: (transfer full): A newly created #XfdashboardModelIter
 */
XfdashboardModelIter* xfdashboard_model_iter_new_for_row(XfdashboardModel *inModel, gint inRow)
{
	XfdashboardModelIter			*iter;
	XfdashboardModelPrivate			*modelPriv;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL(inModel), NULL);
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(inModel, inRow), NULL);

	modelPriv=inModel->priv;

	/* Create iterator */
	iter=XFDASHBOARD_MODEL_ITER(g_object_new(XFDASHBOARD_TYPE_MODEL_ITER, NULL));

	/* Set up iterator */
	iter->priv->model=XFDASHBOARD_MODEL(g_object_ref(inModel));
	iter->priv->iter=g_sequence_get_iter_at_pos(modelPriv->data, inRow);

	/* Return newly created iterator */
	return(iter);
}

/**
 * xfdashboard_model_iter_copy:
 * @self: A #XfdashboardModelIter
 *
 * Copies the passed iterator at @self.
 *
 * Returns: (transfer full): A copy of the iterator or %NULL
 */
XfdashboardModelIter* xfdashboard_model_iter_copy(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelIter			*copyIter;

	g_return_val_if_fail(XFDASHBOARD_IS_MODEL_ITER(self), NULL);

	priv=self->priv;

	/* Create iterator */
	copyIter=XFDASHBOARD_MODEL_ITER(g_object_new(XFDASHBOARD_TYPE_MODEL_ITER, NULL));

	/* Set up iterator to be a copy of given iterator */
	copyIter->priv->model=XFDASHBOARD_MODEL(g_object_ref(priv->model));
	copyIter->priv->iter=priv->iter;

	/* Return copy of iterator */
	return(copyIter);
}

/**
 * xfdashboard_model_iter_next:
 * @self: A #XfdashboardModelIter
 *
 * Updates the iterator at @self to point at the next item in the model it
 * belongs to. If the item at the new row is filtered, the iterator will be
 * updated and not skipped.
 *
 * Returns: %TRUE if the iterator could be updated to point to new item,
 *   otherwise %FALSE.
 */
gboolean xfdashboard_model_iter_next(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;
	GSequenceIter					*newIter;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, FALSE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;

	/* If no iterator was initialized then create an iterator pointing
	 * to begin of model's data ...
	 */
	if(!priv->iter)
	{
		/* Get and set iterator pointing to begin of model's data */
		newIter=g_sequence_get_begin_iter(modelPriv->data);
	}
		/* ... otherwise move iterator to next item in model's data */
		else
		{
			/* Move iterator to next item in model's data */
			newIter=g_sequence_iter_next(priv->iter);
		}

	/* If iterator is invalid or end of model's data is reached
	 * return FALSE here.
	 */
	if(!newIter ||
		g_sequence_iter_is_end(newIter))
	{
		return(FALSE);
	}

	/* New iterator is valid so set it */
	priv->iter=newIter;

	/* If we get here then all went well and we can return TRUE */
	return(TRUE);
}

/**
 * xfdashboard_model_iter_prev:
 * @self: A #XfdashboardModelIter
 *
 * Updates the iterator at @self to point at the previous item in the model it
 * belongs to. If the item at the new row is filtered, the iterator will be
 * updated and not skipped.
 *
 * Returns: %TRUE if the iterator could be updated to point to new item,
 *   otherwise %FALSE.
 */
gboolean xfdashboard_model_iter_prev(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;
	GSequenceIter					*newIter;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, FALSE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;

	/* If no iterator was initialized then create an iterator pointing
	 * to end of model's data ...
	 */
	if(!priv->iter)
	{
		/* Get and set iterator pointing to end of model's data */
		newIter=g_sequence_get_end_iter(modelPriv->data);
	}
		/* ... otherwise move iterator to previous item in model's data */
		else
		{
			/* Move iterator to next item in model's data */
			newIter=g_sequence_iter_prev(priv->iter);
		}

	/* If iterator is invalid or begin of model's data is reached
	 * return FALSE here.
	 */
	if(!newIter ||
		g_sequence_iter_is_begin(newIter))
	{
		return(FALSE);
	}

	/* New iterator is valid so set it */
	priv->iter=newIter;

	/* If we get here then all went well and we can return TRUE */
	return(TRUE);
}

/**
 * xfdashboard_model_iter_move_to_row:
 * @self: A #XfdashboardModelIter
 * @inRow: The row to point to
 *
 * Updates the iterator at @self to point at the requested row at @inRow at the
 * model it belongs to. If the item at the requested row is filtered, the iterator
 * will be updated and not skipped.
 *
 * Returns: %TRUE if the iterator could be updated to point to new item,
 *   otherwise %FALSE.
 */
gboolean xfdashboard_model_iter_move_to_row(XfdashboardModelIter *self, gint inRow)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, FALSE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;

	/* Check that requested row is within range */
	g_return_val_if_fail(_xfdashboard_model_is_valid_row(priv->model, inRow), FALSE);

	/* Move iterator to requested row */
	priv->iter=g_sequence_get_iter_at_pos(modelPriv->data, inRow);

	/* If we get here then all went well and we can return TRUE */
	return(TRUE);
}

/**
 * xfdashboard_model_iter_get_model:
 * @self: A #XfdashboardModelIter
 *
 * Retrieves the model this iterator at @self belongs to.
 *
 * Returns: (transfer none): The #XfdashboardModel this iterator belongs to
 */
XfdashboardModel* xfdashboard_model_iter_get_model(XfdashboardModelIter *self)
{
	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, FALSE), FALSE);

	return(self->priv->model);
}

/**
 * xfdashboard_model_iter_get_row:
 * @self: A #XfdashboardModelIter
 *
 * Retrieves the row this iterator at @self is pointing to.
 *
 * Returns: The row this iterator points to
 */
guint xfdashboard_model_iter_get_row(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	gint							position;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, TRUE), 0);

	priv=self->priv;

	/* Get position from iterator */
	position=g_sequence_iter_get_position(priv->iter);
	if(position<0) position=0;

	/* Return position (maybe corrected for unsigned integer) */
	return((guint)position);
}

/**
 * xfdashboard_model_iter_get:
 * @self: A #XfdashboardModelIter
 *
 * Retrieves the item from row and model, this iterator at @self is pointing to.
 *
 * Returns: Pointer to item from iterator
 */
gpointer xfdashboard_model_iter_get(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, TRUE), NULL);

	priv=self->priv;

	/* Get item of model this iterator belongs to */
	return(g_sequence_get(priv->iter));
}

/**
 * xfdashboard_model_iter_set:
 * @self: A #XfdashboardModelIter
 * @inData: The item to store
 *
 * Sets or replaces the item at row and model, this iterator at @self is
 * pointing to, with the item at @inData.
 *
 * If a callback function to free data was set when model was created with
 * xfdashboard_model_new_with_free_data() or by setting the property
 * XfdashboardModel:free-data-callback, it is called with the item at the row
 * before it is changed.
 *
 * Returns: %TRUE if row was changed or %FALSE if it failed.
 */
gboolean xfdashboard_model_iter_set(XfdashboardModelIter *self, gpointer inData)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, TRUE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;

	/* If a function at model is provided to free data on removal
	 * then call it now.
	 */
	if(modelPriv->freeDataCallback)
	{
		gpointer					oldData;

		/* Get data to remove */
		oldData=g_sequence_get(priv->iter);

		/* Call function to free data */
		(modelPriv->freeDataCallback)(oldData);
	}

	/* Set new data at iterator */
	g_sequence_set(priv->iter, inData);

	/* Emit signal */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_CHANGED], 0, self);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_iter_remove:
 * @self: A #XfdashboardModelIter
 *
 * Removes the item at row and model, this iterator at @self is pointing to.
 *
 * If a callback function to free data was set when model was created with
 * xfdashboard_model_new_with_free_data() or by setting the property
 * XfdashboardModel:free-data-callback, it is called with the item at the row
 * before it is removed.
 *
 * Returns: %TRUE if row was remvoed or %FALSE if it failed.
 */
gboolean xfdashboard_model_iter_remove(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, TRUE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;

	/* Emit signal before removal to give signal handlers a changed
	 * to access the data at iterator a last time.
	 */
	g_signal_emit(self, XfdashboardModelSignals[SIGNAL_ROW_REMOVED], 0, self);

	/* If a function at model is provided to free data on removal
	 * then call it now.
	 */
	if(modelPriv->freeDataCallback)
	{
		gpointer					oldData;

		/* Get data to remove */
		oldData=g_sequence_get(priv->iter);

		/* Call function to free data */
		(modelPriv->freeDataCallback)(oldData);
	}

	/* Remove data from model's data */
	g_sequence_remove(priv->iter);

	/* Return TRUE for success */
	return(TRUE);
}

/**
 * xfdashboard_model_iter_filter:
 * @self: A #XfdashboardModelIter
 *
 * Checks whether the item at row and model, this iterator at @self is pointing
 * to, should be filtered or not using by the  current filtering function set.
 *
 * Returns: %TRUE if the row should be displayed, %FALSE otherwise
 */
gboolean xfdashboard_model_iter_filter(XfdashboardModelIter *self)
{
	XfdashboardModelIterPrivate		*priv;
	XfdashboardModelPrivate			*modelPriv;
	gboolean						isVisible;

	g_return_val_if_fail(_xfdashboard_model_iter_is_valid(self, TRUE), FALSE);

	priv=self->priv;
	modelPriv=priv->model->priv;
	isVisible=TRUE;

	/* Call user supplied filter callback function to determine if this
	 * row should be filtered or not but only if filter function is set.
	 */
	if(modelPriv->filterCallback)
	{
		/* Determine if row is filtered */
		isVisible=(modelPriv->filterCallback)(self, modelPriv->filterUserData);
	}

	/* Return filter status */
	return(isVisible);
}
