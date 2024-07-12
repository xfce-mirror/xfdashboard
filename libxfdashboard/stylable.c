/*
 * stylable: An interface which can be inherited by widgets and objects
 *           to get styled by a theme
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
 * SECTION:stylable
 * @short_description: A styling interface
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardStylable is an interface to enable an object to be stylable by
 * themes, see also #XfdashboardThemeCSS.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/stylable.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/marshal.h>
#include <libxfdashboard/theme.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>


/* Define this interface in GObject system */
G_DEFINE_INTERFACE(XfdashboardStylable,
					xfdashboard_stylable,
					G_TYPE_OBJECT)

/* Signals */
enum
{
	/* Signals */
	SIGNAL_STYLE_REVALIDATED,

	SIGNAL_CLASS_ADDED,
	SIGNAL_CLASS_REMOVED,

	SIGNAL_PSEUDO_CLASS_ADDED,
	SIGNAL_PSEUDO_CLASS_REMOVED,

	/* Actions */
	ACTION_ADD_CLASSES,
	ACTION_REMOVE_CLASSES,
	ACTION_TOGGLE_CLASSES,
	ACTION_APPLY_CLASSES,

	SIGNAL_LAST
};

static guint XfdashboardStylableSignals[SIGNAL_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, vfunc) \
	g_warning("Object of type %s does not implement required virtual function XfdashboardStylable::%s",\
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

#define XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED_CLASS(klass, vfunc) \
	g_warning("Class of type %s does not implement required virtual function XfdashboardStylable::%s",\
				G_OBJECT_CLASS_NAME(klass), \
				vfunc);

#define XFDASHBOARD_STYLABLE_PRIVATE_QUARK		(_xfdashboard_stylable_private_ref_quark())

static GParamSpecPool		*_xfdashboard_stylable_properties_pool=NULL;

typedef struct _XfdashboardStylablePrivate		XfdashboardStylablePrivate;
struct _XfdashboardStylablePrivate
{
	gchar				*classes;
	gchar				*pseudoClasses;

	gboolean			invalid;
	GHashTable			*lastThemeStyleSet;

	guint				stateFlagsChangedID;
	guint				mapSignalID;
	guint				parentChangedID;
	guint				nameChangedID;
};

/* A mapping of Gtk+/xfdashboard CSS pseudo-class from/to widget's state flag.
 * Keep it in sync with gtk/gtkcssselector.c of Gtk+ but remove deprecated ones
 * and those having no state flag (means 0). This map must also have unique
 * names and flags - no duplicates.
 */
typedef struct _XfdashboardStylablePseudoClassStateFlagMap			XfdashboardStylablePseudoClassStateFlagMap;
struct _XfdashboardStylablePseudoClassStateFlagMap
{
	const gchar			*name;
	GtkStateFlags		flag;
};

static XfdashboardStylablePseudoClassStateFlagMap		_xfdashboard_stylable_pseudo_class_state_flags_map[]=
														{
															/* GTK+ CSS pseudo-classes must come first */
															{ "active", GTK_STATE_FLAG_ACTIVE },
															{ "hover", GTK_STATE_FLAG_PRELIGHT },
															{ "selected", GTK_STATE_FLAG_SELECTED },
															{ "disabled", GTK_STATE_FLAG_INSENSITIVE },
															{ "indeterminate", GTK_STATE_FLAG_INCONSISTENT },
															{ "focus", GTK_STATE_FLAG_FOCUSED },
															{ "backdrop", GTK_STATE_FLAG_BACKDROP },
															{ "dir(ltr)", GTK_STATE_FLAG_DIR_LTR },
															{ "dir(rtl)", GTK_STATE_FLAG_DIR_RTL },
															{ "link", GTK_STATE_FLAG_LINK },
															{ "visited", GTK_STATE_FLAG_VISITED },
															{ "checked", GTK_STATE_FLAG_CHECKED },
															{ "drop(active)", GTK_STATE_FLAG_DROP_ACTIVE },

															{ NULL, 0 }
														};

/* Forward declarations */
static XfdashboardStylablePrivate* _xfdashboard_stylable_get_private(XfdashboardStylable *self);


/* Convert a pseudo-class of Gtk+ or xfdashboard to a widget state flag */
static GtkStateFlags _xfdashboard_stylable_pseudo_class_to_state(const gchar *inPseudoClass)
{
	XfdashboardStylablePseudoClassStateFlagMap		*iter;

	g_return_val_if_fail(inPseudoClass && *inPseudoClass, 0);

	/* Iterate through map, lookup pseudo-class and return state flag */
	iter=_xfdashboard_stylable_pseudo_class_state_flags_map;
	while(iter->name)
	{
		/* Check if currently iterated pseudo-class in map matches the requested
		 * pseudo-class. If it matches, return the current iterated state flag.
		 */
		if(g_strcmp0(inPseudoClass, iter->name)==0)
		{
			return(iter->flag);
		}

		/* Move iterator to next entry */
		iter++;
	}

	/* If we get here, we did not find a matching pseudo-class in the map and
	 * could not convert pseudo-class to a state flag of widget.
	 */
	return(0);
}

/* Convert widget state flags to pseudo-classes of Gtk+ and xfdashboard  */
static gchar* _xfdashboard_stylable_state_to_pseudo_class(GtkStateFlags inFlags)
{
	XfdashboardStylablePseudoClassStateFlagMap		*iter;
	GString											*pseudoClasses;
	gchar											*result;

	pseudoClasses=NULL;

	/* Iterate through map, lookup state flag and add pseudo-class */
	iter=_xfdashboard_stylable_pseudo_class_state_flags_map;
	while(iter->name)
	{
		/* Check if currently iterated state flag matches requested ones.
		 * If it matches, add pseudo-class to final string.
		 */
		if(inFlags & iter->flag)
		{
			if(!pseudoClasses) pseudoClasses=g_string_new(":");
				else pseudoClasses=g_string_append(pseudoClasses, ":");

			pseudoClasses=g_string_append(pseudoClasses, iter->name);
		}

		/* Move iterator to next entry */
		iter++;
	}

	/* Extract and return string for pseudo-classes */
	result=NULL;
	if(pseudoClasses) result=g_string_free(pseudoClasses, FALSE);

	return(result);
}

/* Quark declarations */
static GQuark _xfdashboard_stylable_private_ref_quark(void)
{
	return(g_quark_from_static_string("xfdashboard-stylable-private-quark"));
}

/* Invalid stylable object and all its children if it has any */
static void _xfdashboard_stylable_invalidate_recursive(GObject *inObject)
{
	GtkWidget						*iter;

	g_return_if_fail(G_IS_OBJECT(inObject));

	/* If object is stylable then invalidate it to get its style recomputed */
	if(XFDASHBOARD_IS_STYLABLE(inObject))
	{
		xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(inObject));
	}

	/* If object is a widget then recompute styles for all children in this
	 * widget recursively.
	 */
	if(GTK_IS_WIDGET(inObject))
	{
		for(iter=gtk_widget_get_first_child(GTK_WIDGET(inObject)); iter; iter=gtk_widget_get_next_sibling(iter))
		{
			/* Invalid currently iterated child */
			_xfdashboard_stylable_invalidate_recursive(G_OBJECT(iter));
		}
	}
}

/* State flags of widget changed, so update pseudo-classes */
static void _xfdashboard_stylable_on_widget_state_flags_changed(GtkWidget *inWidget,
																GtkStateFlags inOldFlags,
																gpointer inUserData)
{
	XfdashboardStylablePrivate		*priv;
	GtkStateFlags					newFlags;
	GtkStateFlags					addedFlags;
	GtkStateFlags					removedFlags;
	GString							*newPseudoClasses;
	gboolean						didChange;

	g_return_if_fail(GTK_IS_WIDGET(inWidget));
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(inWidget));

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(XFDASHBOARD_STYLABLE(inWidget));

	/* Get current new state flags of widget */
	newFlags=gtk_widget_get_state_flags(inWidget);

	/* Get state flags added and removed */
	addedFlags=newFlags & ~inOldFlags;
	removedFlags=inOldFlags & ~newFlags;

	/* Iterate through list of currently set pseudo-classes and remove any entry
	 * in list matching either added or removed state flags. We also remove
	 * those entries which match the added ones as they will be re-added later
	 * in an easy way.
	 */
	didChange=FALSE;
	newPseudoClasses=NULL;
	if(priv->pseudoClasses)
	{
		gchar					**oldPseudoClasses, **iter;
		GtkStateFlags			flag;

		/* Create new temporary string with all current pseudo-classes
		 * separated by colon not matching pseudo-class to remove.
		 * Set this new string representing list of pseudo-classes.
		 */
		iter=oldPseudoClasses=g_strsplit(priv->pseudoClasses, ":", -1);
		while(*iter)
		{
			/* Skip empty entries */
			if(!*iter || !*iter[0])
			{
				/* Move iterator to next entry */
				iter++;
				continue;
			}

			/* Try to resolve currently iterated pseudo-class into state flag */
			flag=_xfdashboard_stylable_pseudo_class_to_state(*iter);

			/* Skip if flag matches any added or removed flag */
			if((flag & addedFlags) ||
				(flag & removedFlags))
			{
				/* Set flag that pseudo-class will change */
				didChange=TRUE;

				/* Move iterator to next entry */
				iter++;
				continue;
			}

			/* Keep currently iterated pseudo-class */
			if(!newPseudoClasses) newPseudoClasses=g_string_new(":");
				else newPseudoClasses=g_string_append(newPseudoClasses, ":");

			newPseudoClasses=g_string_append(newPseudoClasses, *iter);

			/* Move iterator to next entry */
			iter++;
		}

		/* Release allocated resources */
		g_strfreev(oldPseudoClasses);
	}

	/* Add pseudo-classes for added flags if any flag was added */
	if(addedFlags)
	{
		gchar						*addedPseudoClasses;

		/* Convert added flags to pseudo-classes */
		addedPseudoClasses=_xfdashboard_stylable_state_to_pseudo_class(addedFlags);

		/* Add converted pseudo-classes for added flags to new pseudo-classes */
		if(!newPseudoClasses) newPseudoClasses=g_string_new(addedPseudoClasses);
			else newPseudoClasses=g_string_append(newPseudoClasses, addedPseudoClasses);

		/* Release allocated resources */
		g_free(addedPseudoClasses);

		/* Set flag that pseudo-class will change */
		didChange=TRUE;
	}

	/* Set new pseudo-classes if any change happened */
	if(didChange)
	{
		/* Release old pseudo-classes */
		if(priv->pseudoClasses)
		{
			g_free(priv->pseudoClasses);
			priv->pseudoClasses=NULL;
		}

		/* Convert widget stage flags to pseudo-classes */
		if(newPseudoClasses)
		{
			priv->pseudoClasses=g_string_free(newPseudoClasses, FALSE);
		}

		/* Invalide styling to get it recomputed */
		_xfdashboard_stylable_invalidate_recursive(XFDASHBOARD_STYLABLE(inWidget));

		g_message("%s: changed %s@%p -> pseudo=%s", __FUNCTION__, G_OBJECT_TYPE_NAME(inWidget), inWidget, priv->pseudoClasses);
	}
}

/* Widget will be mapped, so revalidate style if it is still invalid */
static void _xfdashboard_stylable_on_widget_mapped(GtkWidget *inWidget,
													gpointer inUserData)
{
	XfdashboardStylable				*self;
	XfdashboardStylablePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(inWidget));
	g_return_if_fail(GTK_IS_WIDGET(inWidget));

	self=XFDASHBOARD_STYLABLE(inWidget);

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(self);

	/* If style of widget is still invalid, then revalidate only this widget */
	if(priv->invalid)
	{
		xfdashboard_stylable_invalidate(self);
	}
}

/* Widget was (re)named */
static void _xfdashboard_stylable_on_widget_name_changed(GObject *inObject,
															GParamSpec *inSpec,
															gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(inObject));
	g_return_if_fail(GTK_IS_WIDGET(inObject));

	/* Invalide styling to get it recomputed because its ID (from point
	 * of view of css) has changed. Also invalidate children as they
	 * might reference the old, invalid ID or the new, valid one.
	 */
	_xfdashboard_stylable_invalidate_recursive(inObject);
}

/* Widget got a new parent, so its widget path has changed and the style of
 * widget needs to be invalidated.
 */
static void _xfdashboard_stylable_on_widget_parent_changed(GObject *inObject,
															GParamSpec *inSpec,
															gpointer inUserData)
{
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(inObject));
	g_return_if_fail(GTK_IS_WIDGET(inObject));

	/* Invalide styling to get it recomputed because the widget path (from point
	 * of view of css) has changed. Also invalidate children as they might
	 * reference the old, invalid parent or the new, valid one.
	 */
	_xfdashboard_stylable_invalidate_recursive(G_OBJECT(inObject));
}

/* Destroy private data of stylable object */
static void _xfdashboard_stylable_destroy_private(XfdashboardStylablePrivate *inData)
{
	/* Do nothing if no private data was passed */
	if(!inData) return;

	/* Free data in private data */
	if(inData->pseudoClasses) g_free(inData->pseudoClasses);
	if(inData->classes) g_free(inData->classes);

	/* Free private data structure */
	g_slice_free(XfdashboardStylablePrivate, inData);
}

/* Get private data of stylable object */
static XfdashboardStylablePrivate* _xfdashboard_stylable_get_private(XfdashboardStylable *self)
{
	XfdashboardStylablePrivate		*priv;
	gchar							**classes;
	gchar							**iter;
	GString							*convertedClasses;
	GtkStateFlags					flags;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	/* Get private data of stylable object */
	priv=g_object_get_qdata(G_OBJECT(self), XFDASHBOARD_STYLABLE_PRIVATE_QUARK);

	/* Create private data if none was set at object yet */
	if(!priv)
	{
		/* Creata private data structure */
		priv=g_slice_new0(XfdashboardStylablePrivate);

		/* Get current classes and pseudo-classes of widget if it is derived
		 * from GtkWidget.
		 */
		if(GTK_IS_WIDGET(self))
		{
			/* Convert classes */
			classes=gtk_widget_get_css_classes(GTK_WIDGET(self));
			convertedClasses=NULL;
			for(iter=classes; *iter; iter++)
			{
				if(!convertedClasses) convertedClasses=g_string_new("");
					else convertedClasses=g_string_append(convertedClasses, ".");
				convertedClasses=g_string_append(convertedClasses, *iter);
			}
			if(convertedClasses) priv->classes=g_string_free(convertedClasses, FALSE);
			g_strfreev(classes);

			/* Convert widget stage flags to pseudo-classes */
			flags=gtk_widget_get_state_flags(GTK_WIDGET(self));
			priv->pseudoClasses=_xfdashboard_stylable_state_to_pseudo_class(flags);

			/* Connect to "state-flags-changed" of widget to handle state flag
			 * changes resulting in updating pseudo-classes.
			 */
			priv->stateFlagsChangedID=g_signal_connect(self,
														"state-flags-changed",
														G_CALLBACK(_xfdashboard_stylable_on_widget_state_flags_changed),
														NULL);

			/* Connect to "map" signal of widget to handle style revalidations
			 * when widget gets visible.
			 */
			priv->mapSignalID=g_signal_connect(self,
												"map",
												G_CALLBACK(_xfdashboard_stylable_on_widget_mapped),
												NULL);

			/* Connect to notification when property "parent" of widget has
			 * changed to handle new widget path as widget has a new parent.
			 */
			priv->parentChangedID=g_signal_connect(self,
													"notify::parent",
													G_CALLBACK(_xfdashboard_stylable_on_widget_parent_changed),
													NULL);

			/* Connect to notification when property "name" of widget has
			 * changed to handle new widget path because of changed ID.
			 */
			priv->nameChangedID=g_signal_connect(self,
													"notify::name",
													G_CALLBACK(_xfdashboard_stylable_on_widget_name_changed),
													NULL);
		}

		/* Store created private data structute at object */
		g_object_set_qdata_full(G_OBJECT(self),
								XFDASHBOARD_STYLABLE_PRIVATE_QUARK,
								priv,
								(GDestroyNotify)_xfdashboard_stylable_destroy_private);
	}

	/* Return private data of stylable object */
	return(priv);
}

/* Create list of added and removed classes by difference of current classes
 * string and new/wanted classes string.
 */
static void _xfdashboard_stylable_split_into_added_removed_lists(const gchar *inCurrentClasses,
																	const gchar *inNewClasses,
																	gchar *inDelimiter,
																	GSList **outAddedClasses,
																	GSList **outRemovedClasses)
{
	gchar			**currentClasses;
	gchar			**newClasses;
	gchar			**iter;
	gchar			**iterDest;

	g_return_if_fail(inDelimiter!=NULL && *inDelimiter);
	g_return_if_fail(outAddedClasses!=NULL && *outAddedClasses==NULL);
	g_return_if_fail(outRemovedClasses!=NULL && *outRemovedClasses==NULL);

	/* Split current classes string into tokens */
	currentClasses=NULL;
	if(inCurrentClasses) currentClasses=g_strsplit(inCurrentClasses, inDelimiter, -1);

	/* Split new classes string into tokens */
	newClasses=NULL;
	if(inNewClasses) newClasses=g_strsplit(inNewClasses, inDelimiter, -1);

	/* Create list of added classes */
	for(iter=newClasses; iter && *iter; iter++)
	{
		/* Skip empty strings */
		if(!**iter) continue;

		/* Iterate through current classes and stop further iteration if a match
		 * was found. If no match is found, add added class to list.
		 */
		for(iterDest=currentClasses; iterDest && *iterDest; iterDest++)
		{
			/* Skip empty strings */
			if(!**iterDest) continue;

			/* If new class matches current class, stop iteration */
			if(g_strcmp0(*iterDest, *iter)==0) break;
		}

		/* If pointer of iterator for current classes is NULL, then no match
		 * was found and we have to add the iterated new class to list of added
		 * classes.
		 */
		if(!iterDest || !*iterDest)
		{
			*outAddedClasses=g_slist_prepend(*outAddedClasses, g_strdup(*iter));
		}
	}

	/* Create list of removed classes */
	for(iter=currentClasses; iter && *iter; iter++)
	{
		/* Skip empty strings */
		if(!**iter) continue;

		/* Iterate through new classes and stop further iteration if a match
		 * was found. If no match is found, add removed class to list.
		 */
		for(iterDest=newClasses; iterDest && *iterDest; iterDest++)
		{
			/* Skip empty strings */
			if(!**iterDest) continue;

			/* If current class matches new class, stop iteration */
			if(g_strcmp0(*iterDest, *iter)==0) break;
		}

		/* If pointer of iterator for new classes is NULL, then no match
		 * was found and we have to add the iterated current class to list of
		 * removed classes.
		 */
		if(!iterDest || !*iterDest)
		{
			*outRemovedClasses=g_slist_prepend(*outRemovedClasses, g_strdup(*iter));
		}
	}

	/* Release allocated resources */
	if(currentClasses) g_strfreev(currentClasses);
	if(newClasses) g_strfreev(newClasses);
}

/* Check if haystack contains needle.
 * The haystack is a string representing a list which entries is seperated
 * by a seperator character. This function looks up the haystack if it
 * contains an entry matching the needle and returns TRUE in this case.
 * Otherwise FALSE is returned. A needle length of -1 signals that needle
 * is a NULL-terminated string and length should be determine automatically.
 */
static gboolean _xfdashboard_stylable_list_contains(const gchar *inNeedle,
													gint inNeedleLength,
													const gchar *inHaystack,
													gchar inSeperator)
{
	const gchar					*start;

	g_return_val_if_fail(inNeedle && *inNeedle!=0, FALSE);
	g_return_val_if_fail(inNeedleLength>0 || inNeedleLength==-1, FALSE);
	g_return_val_if_fail(inHaystack && *inHaystack!=0, FALSE);
	g_return_val_if_fail(inSeperator, FALSE);

	/* If given length of needle is negative it is a NULL-terminated string */
	if(inNeedleLength<0) inNeedleLength=strlen(inNeedle);

	/* Lookup needle in haystack */
	for(start=inHaystack; start; start=strchr(start, inSeperator))
	{
		gint					length;
		gchar					*nextEntry;

		/* Move to character after separator */
		if(start[0]==inSeperator) start++;

		/* Find end of this haystack entry */
		nextEntry=strchr(start, inSeperator);
		if(!nextEntry) length=strlen(start);
			else length=nextEntry-start;

		/* If enrty in haystack is not of same length as needle,
		 * then it is not a match
		 */
		if(length!=inNeedleLength) continue;

		if(!strncmp(inNeedle, start, inNeedleLength)) return(TRUE);
	}

	/* Needle was not found */
	return(FALSE);
}

/* Get parameter specification of stylable properties and add them to hashtable.
 * If requested do it recursively over all parent classes.
 */
static void _xfdashboard_stylable_hashtable_get_all_stylable_param_specs(GHashTable *ioHashtable, GObjectClass *inClass)
{
	GList						*paramSpecs, *entry;
	GObjectClass				*parentClass;

	g_return_if_fail(G_IS_OBJECT_CLASS(inClass));
	g_return_if_fail(ioHashtable);

	/* If no pool was set up yet, return immediately as there are no registered
	 * stylable properties yet to lookup and collect.
	 */
	if(!_xfdashboard_stylable_properties_pool) return;

	/* Get list of all parameter specification registered for class */
	paramSpecs=g_param_spec_pool_list_owned(_xfdashboard_stylable_properties_pool, G_OBJECT_CLASS_TYPE(inClass));
	for(entry=paramSpecs; entry; entry=g_list_next(entry))
	{
		GParamSpec				*paramSpec=G_PARAM_SPEC(entry->data);

		/* Only add parameter specification which aren't already in hashtable */
		if(paramSpec &&
			!g_hash_table_lookup_extended(ioHashtable, g_param_spec_get_name(paramSpec), NULL, NULL))
		{
			g_hash_table_insert(ioHashtable,
									g_strdup(g_param_spec_get_name(paramSpec)),
									g_param_spec_ref(paramSpec));
		}
	}
	g_list_free(paramSpecs);

	/* Call us recursive for parent class if it exists and requested */
	parentClass=g_type_class_peek_parent(inClass);
	if(parentClass) _xfdashboard_stylable_hashtable_get_all_stylable_param_specs(ioHashtable, parentClass);
}

/* Default implementation of virtual function "get_stylable_properties" */
static void _xfdashboard_stylable_real_get_stylable_properties(XfdashboardStylable *self, GHashTable *ioStylableProperties)
{
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	/* Set up hashtable of stylable properties for this instance */
	_xfdashboard_stylable_hashtable_get_all_stylable_param_specs(ioStylableProperties, G_OBJECT_GET_CLASS(self));
}

/* Default implementation of virtual function "get_name" */
static const gchar* _xfdashboard_stylable_real_get_name(XfdashboardStylable *self)
{
	const gchar			*name;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	name=NULL;

	/* If object implementing this interface is derived from GtkWidget, get the
	 * name of widget.
	 */
	if(GTK_IS_WIDGET(self)) name=gtk_widget_get_name(GTK_WIDGET(self));

	/* Return determined name for stylable object */
	return(name);
}

/* Default implementation of virtual function "get_parent" */
static XfdashboardStylable* _xfdashboard_stylable_real_get_parent(XfdashboardStylable *self)
{
	XfdashboardStylable		*parent;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	parent=NULL;

	/* If object implementing this interface is derived from GtkWidget, get
	 * the stylable parent widget of widget.
	 */
	if(GTK_IS_WIDGET(self))
	{
		GtkWidget			*parentWidget;

		/* Get parent and if parent stylable set parent as result */
		parentWidget=gtk_widget_get_parent(GTK_WIDGET(self));
		if(parentWidget &&
			XFDASHBOARD_IS_STYLABLE(parentWidget))
		{
			parent=XFDASHBOARD_STYLABLE(parentWidget);
		}
	}

	/* Return stylable parent */
	return(parent);
}

/* Default implementation of virtual function "get_classes" */
static const gchar* _xfdashboard_stylable_real_get_classes(XfdashboardStylable *self)
{
	XfdashboardStylablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(self);

	/* Return currently set CSS classes from private data */
	return(priv->classes);
}

/* Default implementation of virtual function "set_classes" */
static void _xfdashboard_stylable_real_set_classes(XfdashboardStylable *self, const gchar *inClasses)
{
	XfdashboardStylablePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(self);

	/* Set new CSS classes if changed */
	if(g_strcmp0(priv->classes, inClasses))
	{
		/* Release old CSS classes set at private data */
		if(priv->classes)
		{
			g_free(priv->classes);
			priv->classes=NULL;
		}

		/* Set new CSS classes at private data */
		if(inClasses)
		{
			priv->classes=g_strdup(inClasses);
		}

		/* Invalidate style to get it restyled and redrawn. Also invalidate
		 * children as they might reference the old, invalid classes or the new,
		 * valid ones.
		 */
		_xfdashboard_stylable_invalidate_recursive(G_OBJECT(self));
	}
}

/* Default implementation of virtual function "get_pseudo_classes" */
static const gchar* _xfdashboard_stylable_real_get_pseudo_classes(XfdashboardStylable *self)
{
	XfdashboardStylablePrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(self);

	/* Return currently set CSS pseudo-classes from private data */
	return(priv->pseudoClasses);
}

/* Default implementation of virtual function "set_pseudo_classes" */
static void _xfdashboard_stylable_real_set_pseudo_classes(XfdashboardStylable *self, const gchar *inPseudoClasses)
{
	XfdashboardStylablePrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	/* Get private data of stylable object */
	priv=_xfdashboard_stylable_get_private(self);

	/* Set new CSS classes if changed */
	if(g_strcmp0(priv->pseudoClasses, inPseudoClasses))
	{
		/* Release old CSS classes set at private data */
		if(priv->pseudoClasses)
		{
			g_free(priv->pseudoClasses);
			priv->pseudoClasses=NULL;
		}

		/* Set new CSS classes at private data */
		if(inPseudoClasses)
		{
			priv->pseudoClasses=g_strdup(inPseudoClasses);
		}

		/* Invalidate style to get it restyled and redrawn. Also invalidate
		 * children as they might reference the old, invalid classes or the new,
		 * valid ones.
		 */
		_xfdashboard_stylable_invalidate_recursive(G_OBJECT(self));
	}
}

/* Remove entries from hashtable whose key is a duplicate in other hashtable
 * which is given in user data.
 */
static gboolean _xfdashboard_stylable_hashtable_is_duplicate_key(gpointer inKey,
																	gpointer inValue,
																	gpointer inUserData)
{
	GHashTable			*otherHashtable=(GHashTable*)inUserData;

	return(g_hash_table_lookup_extended(otherHashtable, inKey, NULL, NULL));
}

/* Default implementation of virtual function "invalidate" */
static void _xfdashboard_stylable_real_invalidate(XfdashboardStylable *self)
{
	XfdashboardStylablePrivate	*priv;
	XfdashboardTheme			*theme;
	XfdashboardThemeCSS			*themeCSS;
	GHashTable					*possibleStyleSet;
	GParamSpec					*paramSpec;
	GHashTableIter				hashIter;
	GHashTable					*themeStyleSet;
	gchar						*styleName;
	XfdashboardThemeCSSValue	*styleValue;
	gboolean					didChange;
#ifdef DEBUG
	gboolean					doDebug=FALSE;
#endif

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	priv=_xfdashboard_stylable_get_private(self);
	didChange=FALSE;

	/* Set invalid flag, just in case the revalidation of style cannot happen */
	priv->invalid=TRUE;

	/* Only recompute style for non-widgets or mapped widgets */
	if(GTK_IS_WIDGET(self) && !gtk_widget_get_mapped(GTK_WIDGET(self))) return;

	/* Get theme */
	theme=xfdashboard_core_get_theme(NULL);

	/* Get theme CSS */
	themeCSS=xfdashboard_theme_get_css(theme);

	/* First get list of all stylable properties of this and parent classes.
	 * It is used to determine if key in theme style sets are valid.
	 */
	possibleStyleSet=xfdashboard_stylable_get_properties(self);
	if(!possibleStyleSet)
	{
		g_warning("Object of type %s has no stylable properties", G_OBJECT_TYPE_NAME(self));

		/* Reset invalid flag because we cannot do anything with this object */
		priv->invalid=FALSE;

		/* Do nothing and return from here */
		return;
	}

#ifdef DEBUG
	if(doDebug)
	{
		gint					i=0;
		gchar					*defaultsKey;
		GValue					defaultsVal=G_VALUE_INIT;
		gchar					*defaultsValStr;
		GParamSpec				*realParamSpec;

		XFDASHBOARD_DEBUG(self, STYLE,
							"Got %u param specs for %s@%p with class '%s' and pseudo-class '%s'",
							possibleStyleSet ? g_hash_table_size(possibleStyleSet) : 0,
							G_OBJECT_TYPE_NAME(self),
							self,
							priv->classes,
							priv->pseudoClasses);

		g_hash_table_iter_init(&hashIter, possibleStyleSet);
		while(g_hash_table_iter_next(&hashIter, (gpointer*)&defaultsKey, (gpointer*)&paramSpec))
		{
			realParamSpec=g_param_spec_get_redirect_target(paramSpec);

			g_value_init(&defaultsVal, G_PARAM_SPEC_VALUE_TYPE(realParamSpec));
			g_param_value_set_default(realParamSpec, &defaultsVal);

			defaultsValStr=g_strdup_value_contents(&defaultsVal);
			XFDASHBOARD_DEBUG(self, STYLE,
								"%d: param spec [%s] %s=%s\n",
								++i,
								G_OBJECT_TYPE_NAME(self),
								defaultsKey,
								defaultsValStr);
			g_free(defaultsValStr);

			g_value_unset(&defaultsVal);
		}

		XFDASHBOARD_DEBUG(self, STYLE, "End of param specs");
	}
#endif

	/* Get style information from theme */
	themeStyleSet=xfdashboard_theme_css_get_properties(themeCSS, XFDASHBOARD_STYLABLE(self));

#ifdef DEBUG
	if(doDebug)
	{
		gint					i=0;

		XFDASHBOARD_DEBUG(self, STYLE,
							"Got %u styles from theme for %s@%p with class '%s' and pseudo-class '%s'",
							themeStyleSet ? g_hash_table_size(themeStyleSet) : 0,
							G_OBJECT_TYPE_NAME(self),
							self,
							priv->classes,
							priv->pseudoClasses);

		g_hash_table_iter_init(&hashIter, themeStyleSet);
		while(g_hash_table_iter_next(&hashIter, (gpointer*)&styleName, (gpointer*)&styleValue))
		{
			XFDASHBOARD_DEBUG(self, STYLE,
								"%d: [%s] %s=%s\n",
								++i,
								styleValue->source,
								(gchar*)styleName,
								styleValue->value);
		}

		XFDASHBOARD_DEBUG(self, STYLE, "End of styles from theme");
	}
#endif

	/* The 'property-changed' notification will be freezed and thawed (fired at
	 * once) after all stylable properties of this instance are set.
	 */
	g_object_freeze_notify(G_OBJECT(self));

	/* Iterate through style information retrieved from theme and set the
	 * corresponding property in object instance if key is valid.
	 */
	g_hash_table_iter_init(&hashIter, themeStyleSet);
	while(g_hash_table_iter_next(&hashIter, (gpointer*)&styleName, (gpointer*)&styleValue))
	{
		GValue					cssValue=G_VALUE_INIT;
		GValue					propertyValue=G_VALUE_INIT;
		GParamSpec				*realParamSpec;

		/* Check if key is a valid object property name */
		if(!g_hash_table_lookup_extended(possibleStyleSet, styleName, NULL, (gpointer*)&paramSpec))
		{
#ifdef DEBUG
			g_critical("Object of type %s has no stylable property '%s'", G_OBJECT_TYPE_NAME(self), styleName);
#endif
			continue;
		}

		/* Get original referenced parameter specification. It does not need to
		 * be referenced while converting because it is valid as this value is
		 * stored in hashtable.
		 */
		realParamSpec=g_param_spec_get_redirect_target(paramSpec);

		/* Convert style value to type of object property and set value if
		 * conversion was successful. Otherwise do nothing.
		 */
		g_value_init(&cssValue, G_TYPE_STRING);
		g_value_set_string(&cssValue, styleValue->value);

		g_value_init(&propertyValue, G_PARAM_SPEC_VALUE_TYPE(realParamSpec));

		if(g_param_value_convert(realParamSpec, &cssValue, &propertyValue, FALSE))
		{
			g_object_set_property(G_OBJECT(self), styleName, &propertyValue);
			didChange=TRUE;
#ifdef DEBUG
			if(doDebug)
			{
				gchar					*valstr;

				valstr=g_strdup_value_contents(&propertyValue);
				XFDASHBOARD_DEBUG(self, STYLE,
									"Setting theme value of style property [%s] %s=%s\n",
									G_OBJECT_TYPE_NAME(self),
									styleName,
									valstr);
				g_free(valstr);
			}
#endif
		}
			else
			{
				g_warning("Could not transform CSS string value for property '%s' to type %s of class %s",
							styleName, g_type_name(G_PARAM_SPEC_VALUE_TYPE(realParamSpec)), G_OBJECT_TYPE_NAME(self));
			}

		/* Release allocated resources */
		g_value_unset(&propertyValue);
		g_value_unset(&cssValue);
	}

	/* Now remove all duplicate keys in set of properties we have changed the
	 * last time. The remaining keys determine the properties which were set the
	 * last time but not now and should be restored to their default values.
	 */
	if(priv->lastThemeStyleSet)
	{
		/* Remove duplicate keys from set of last changed properties */
		g_hash_table_foreach_remove(priv->lastThemeStyleSet,
									(GHRFunc)_xfdashboard_stylable_hashtable_is_duplicate_key,
									themeStyleSet);

		/* Iterate through remaining key and restore corresponding object properties
		 * to their default values.
		 */
		g_hash_table_iter_init(&hashIter, priv->lastThemeStyleSet);
		while(g_hash_table_iter_next(&hashIter, (gpointer*)&styleName, (gpointer*)&paramSpec))
		{
			GValue				propertyValue=G_VALUE_INIT;
			GParamSpec			*realParamSpec;

			/* Check if key is a valid object property name */
			if(!g_hash_table_lookup_extended(possibleStyleSet, styleName, NULL, (gpointer*)&paramSpec)) continue;

			/* Get original referenced parameter specification. It does not need
			 * to be referenced while converting because it is valid as this
			 * value is stored in hashtable.
			 */
			realParamSpec=g_param_spec_get_redirect_target(paramSpec);

			/* Initialize property value to its type and default value */
			g_value_init(&propertyValue, G_PARAM_SPEC_VALUE_TYPE(realParamSpec));
			g_param_value_set_default(realParamSpec, &propertyValue);

			/* Set value at object property */
			g_object_set_property(G_OBJECT(self), styleName, &propertyValue);
			didChange=TRUE;
#ifdef DEBUG
			if(doDebug)
			{
				gchar					*valstr;

				valstr=g_strdup_value_contents(&propertyValue);
				XFDASHBOARD_DEBUG(self, STYLE,
									"Restoring default value of style property [%s] %s=%s\n",
									G_OBJECT_TYPE_NAME(self),
									styleName,
									valstr);
				g_free(valstr);
			}
#endif

			/* Release allocated resources */
			g_value_unset(&propertyValue);
		}

		/* Release resources of set of last changed properties as we do not need
		 * it anymore.
		 */
		g_hash_table_unref(priv->lastThemeStyleSet);
		priv->lastThemeStyleSet=NULL;
	}

	/* Remember this set of changed properties for next time to determine properties
	 * which need to be restored to their default value.
	 */
	priv->lastThemeStyleSet=g_hash_table_ref(themeStyleSet);

	/* Release allocated resources */
	g_hash_table_unref(themeStyleSet);
	g_hash_table_unref(possibleStyleSet);

	/* Force a redraw if stylable object is a widget and any change was made */
	if(didChange && GTK_IS_WIDGET(self))
	{
		gtk_widget_queue_draw(GTK_WIDGET(self));
	}

	/* Reset invalid flag because it's done now */
	priv->invalid=FALSE;

	/* All stylable properties are set now. So thaw 'property-changed'
	 * notification now and fire all notifications at once.
	 */
	g_object_thaw_notify(G_OBJECT(self));

	/* Emit 'style-revalidated' signal to notify objects about it's done */
	g_signal_emit(self, XfdashboardStylableSignals[SIGNAL_STYLE_REVALIDATED], 0);
}

/* Default implementation of virtual signal handler "class-added" */
static void _xfdashboard_stylable_on_class_added(XfdashboardStylable *self, const gchar *inClass)
{
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && *inClass);

	/* Add class to widget if derived from GtkWidget */
	if(GTK_IS_WIDGET(self))
	{
		gtk_widget_add_css_class(GTK_WIDGET(self), inClass);
	}
}

/* Default implementation of virtual signal handler "class-removed" */
static void _xfdashboard_stylable_on_class_removed(XfdashboardStylable *self, const gchar *inClass)
{
	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && *inClass);

	/* Add class to widget if derived from GtkWidget */
	if(GTK_IS_WIDGET(self))
	{
		gtk_widget_remove_css_class(GTK_WIDGET(self), inClass);
	}
}

/* Default implementation of virtual signal handler "pseudo-class-added" */
static void _xfdashboard_stylable_on_pseudo_class_added(XfdashboardStylable *self, const gchar *inPseudoClass)
{
	XfdashboardStylablePrivate		*priv;
	GtkStateFlags					currentState;
	GtkStateFlags					pseudoState;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inPseudoClass && *inPseudoClass);

	/* Add class to widget if derived from GtkWidget */
	if(GTK_IS_WIDGET(self))
	{
		/* Get current state of widget */
		currentState=gtk_widget_get_state_flags(GTK_WIDGET(self));

		/* Convert pseudo-class to a widget state */
		pseudoState=_xfdashboard_stylable_pseudo_class_to_state(inPseudoClass);

		/* Set new state of widget */
		priv=_xfdashboard_stylable_get_private(self);

		g_signal_handler_block(G_OBJECT(self), priv->stateFlagsChangedID);
		gtk_widget_set_state_flags(GTK_WIDGET(self), currentState | pseudoState, TRUE);
		g_signal_handler_unblock(G_OBJECT(self), priv->stateFlagsChangedID);
	}
}

/* Default implementation of virtual signal handler "pseudo-class-removed" */
static void _xfdashboard_stylable_on_pseudo_class_removed(XfdashboardStylable *self, const gchar *inPseudoClass)
{
	XfdashboardStylablePrivate		*priv;
	GtkStateFlags					currentState;
	GtkStateFlags					pseudoState;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inPseudoClass && *inPseudoClass);

	/* Add class to widget if derived from GtkWidget */
	if(GTK_IS_WIDGET(self))
	{
		/* Get current state of widget */
		currentState=gtk_widget_get_state_flags(GTK_WIDGET(self));

		/* Convert pseudo-class to a widget state */
		pseudoState=_xfdashboard_stylable_pseudo_class_to_state(inPseudoClass);

		/* Set new state of widget */
		// TODO: Neccessary to block signal handler?
		priv=_xfdashboard_stylable_get_private(self);

		g_signal_handler_block(G_OBJECT(self), priv->stateFlagsChangedID);
		gtk_widget_set_state_flags(GTK_WIDGET(self), currentState & ~pseudoState, TRUE);
		g_signal_handler_unblock(G_OBJECT(self), priv->stateFlagsChangedID);
	}
}

// TODO: /* Default implementation of virtual action signal handler "add-classes" */
// TODO: static gboolean _xfdashboard_stylable_real_add_classes(XfdashboardStylable *self,
														// TODO: XfdashboardFocusable *inSource,
														// TODO: const gchar *inAction,
														// TODO: const gchar *inDetail,
														// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: gchar			**classes;
	// TODO: gchar			**iter;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inDetail && *inDetail, GDK_EVENT_PROPAGATE);

	// TODO: /* Split classes into array of class strings */
	// TODO: classes=xfdashboard_split_string(inDetail, ",");

	// TODO: /* Add classes */
	// TODO: iter=classes;
	// TODO: while(*iter)
	// TODO: {
		// TODO: /* Add class */
		// TODO: xfdashboard_stylable_add_class(self, *iter);

		// TODO: /* Move to next class to handle */
		// TODO: iter++;
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_strfreev(classes);

	// TODO: /* Prevent the default handler being called */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

// TODO: /* Default implementation of virtual action signal handler "remove-classes" */
// TODO: static gboolean _xfdashboard_stylable_real_remove_classes(XfdashboardStylable *self,
															// TODO: XfdashboardFocusable *inSource,
															// TODO: const gchar *inAction,
															// TODO: const gchar *inDetail,
															// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: gchar			**classes;
	// TODO: gchar			**iter;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inDetail && *inDetail, GDK_EVENT_PROPAGATE);

	// TODO: /* Split classes into array of class strings */
	// TODO: classes=xfdashboard_split_string(inDetail, ",");

	// TODO: /* Add classes */
	// TODO: iter=classes;
	// TODO: while(*iter)
	// TODO: {
		// TODO: /* Remove class */
		// TODO: xfdashboard_stylable_remove_class(self, *iter);

		// TODO: /* Move to next class to handle */
		// TODO: iter++;
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_strfreev(classes);

	// TODO: /* Prevent the default handler being called */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

// TODO: /* Default implementation of virtual action signal handler "toggle-classes" */
// TODO: static gboolean _xfdashboard_stylable_real_toggle_classes(XfdashboardStylable *self,
															// TODO: XfdashboardFocusable *inSource,
															// TODO: const gchar *inAction,
															// TODO: const gchar *inDetail,
															// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: gchar			**classes;
	// TODO: gchar			**iter;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inDetail && *inDetail, GDK_EVENT_PROPAGATE);

	// TODO: /* Split classes into array of class strings */
	// TODO: classes=xfdashboard_split_string(inDetail, ",");

	// TODO: /* Toggle classes by adding class if missind and remove class if set */
	// TODO: iter=classes;
	// TODO: while(*iter)
	// TODO: {
		// TODO: /* If class is set, remove it */
		// TODO: if(xfdashboard_stylable_has_class(self, *iter))
		// TODO: {
			// TODO: xfdashboard_stylable_remove_class(self, *iter);
		// TODO: }
			// TODO: /* Otherwise add class */
			// TODO: else
			// TODO: {
				// TODO: xfdashboard_stylable_add_class(self, *iter);
			// TODO: }

		// TODO: /* Move to next class to handle */
		// TODO: iter++;
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_strfreev(classes);

	// TODO: /* Prevent the default handler being called */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }

// TODO: /* Default implementation of virtual action signal handler "set-classes" */
// TODO: static gboolean _xfdashboard_stylable_real_apply_classes(XfdashboardStylable *self,
														// TODO: XfdashboardFocusable *inSource,
														// TODO: const gchar *inAction,
														// TODO: const gchar *inDetail,
														// TODO: GdkEvent *inEvent)
// TODO: {
	// TODO: gchar			**classes;
	// TODO: gchar			**iter;
	// TODO: gchar			*value;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), GDK_EVENT_PROPAGATE);
	// TODO: g_return_val_if_fail(inDetail && *inDetail, GDK_EVENT_PROPAGATE);

	// TODO: /* Split classes into array of class strings */
	// TODO: classes=xfdashboard_split_string(inDetail, ",");

	// TODO: /* Set classes by adding class if class is prefixed with "+" or a prefix is
	 // TODO: * missed and remove class if class is prefixed with "-" which is required.
	 // TODO: */
	// TODO: iter=classes;
	// TODO: while(*iter)
	// TODO: {
		// TODO: value=*iter;

		// TODO: /* If class is prefixed with "-", remove it */
		// TODO: if(*value=='-')
		// TODO: {
			// TODO: value++;
			// TODO: xfdashboard_stylable_remove_class(self, value);
		// TODO: }
			// TODO: /* Otherwise add class but skip optional prefix "+" */
			// TODO: else
			// TODO: {
				// TODO: if(*value=='+') value++;
				// TODO: xfdashboard_stylable_add_class(self, value);
			// TODO: }

		// TODO: /* Move to next class to handle */
		// TODO: iter++;
	// TODO: }

	// TODO: /* Release allocated resources */
	// TODO: g_strfreev(classes);

	// TODO: /* Prevent the default handler being called */
	// TODO: return(GDK_EVENT_STOP);
// TODO: }


/* IMPLEMENTATION: GObject */

/* Interface initialization
 * Set up default functions
 */
void xfdashboard_stylable_default_init(XfdashboardStylableInterface *iface)
{
	static gboolean		initialized=FALSE;
	GParamSpec			*property;

	/* All the following virtual functions must be overridden */
	iface->get_stylable_properties=NULL;

	/* The following virtual functions should be overriden if default
	 * implementation does not fit.
	 */
	iface->get_stylable_properties=_xfdashboard_stylable_real_get_stylable_properties;
	iface->get_name=_xfdashboard_stylable_real_get_name;
	iface->get_parent=_xfdashboard_stylable_real_get_parent;
	iface->get_classes=_xfdashboard_stylable_real_get_classes;
	iface->set_classes=_xfdashboard_stylable_real_set_classes;
	iface->get_pseudo_classes=_xfdashboard_stylable_real_get_pseudo_classes;
	iface->set_pseudo_classes=_xfdashboard_stylable_real_set_pseudo_classes;
	iface->invalidate=_xfdashboard_stylable_real_invalidate;

	iface->class_added=_xfdashboard_stylable_on_class_added;
	iface->class_removed=_xfdashboard_stylable_on_class_removed;
	iface->pseudo_class_added=_xfdashboard_stylable_on_pseudo_class_added;
	iface->pseudo_class_removed=_xfdashboard_stylable_on_pseudo_class_removed;

	// TODO: iface->add_classes=_xfdashboard_stylable_real_add_classes;
	// TODO: iface->remove_classes=_xfdashboard_stylable_real_remove_classes;
	// TODO: iface->toggle_classes=_xfdashboard_stylable_real_toggle_classes;
	// TODO: iface->apply_classes=_xfdashboard_stylable_real_apply_classes;

	/* Define properties, signals and actions */
	if(!initialized)
	{
		/* Define properties */
		/**
		 * XfdashboardStylable:style-classes:
		 *
		 * A string containing the CSS classes set at the stylable object. If
		 * this object has multiple classes set, each class is seperated with a
		 * dot. Only the first class is not prefixed by a dot.
		 */
		property=
			g_param_spec_string("style-classes",
								"Style classes",
								"A list of CSS classes set at stylable object",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
		g_object_interface_install_property(iface, property);

		/**
		 * XfdashboardStylable:style-pseudo-classes:
		 *
		 * A string containing the CSS pseudo classes set at the stylable object.
		 * If this object has multiple pseudo classes set, each pseudo class is
		 * seperated with a colon. Only the first pseudo class is not prefixed
		 * by a colon.
		 */
		property=
			g_param_spec_string("style-pseudo-classes",
								"Style pseudo-classes",
								"A list of CSS pseudo-classes at stylable object",
								NULL,
								G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
		g_object_interface_install_property(iface, property);

		/* Define signals */
		/**
		 * XfdashboardStylable::style-revalidated:
		 * @self: A #XfdashboardStylable
		 *
		 * The ::style-revalidated signal is emitted when the style information
		 * for @self were invalidated and the new style information were calculated
		 * and applied.
		 *
		 * Connecting to this signal is mostly useful for stylable non-actor object,
		 * i.e. objects which are no sub-class of #XfdashboardActor (neither directly
		 * not indirectly) but inherit the #XfdashboardStylable interface, to invalidate
		 * their style information and to get them recalculated and applied.
		 */
		XfdashboardStylableSignals[SIGNAL_STYLE_REVALIDATED]=
			g_signal_new("style-revalidated",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							0,
							NULL,
							NULL,
							g_cclosure_marshal_VOID__VOID,
							G_TYPE_NONE,
							0);

		/**
		 * XfdashboardStylable::class-added:
		 * @self: A #XfdashboardStylable
		 * @inClass: The class added to @self
		 *
		 * This signal is emitted when the class @inClass, e.g. ".foo", was
		 * added to @self.
		 *
		 * This signal is only emitted when the class @inClass added to @self was
		 * not set before. If the class @inClass was already set, this signal will
		 * not be emitted again.
		 */
		XfdashboardStylableSignals[SIGNAL_CLASS_ADDED]=
			g_signal_new("class-added",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardStylableInterface, class_added),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__STRING,
							G_TYPE_NONE,
							1,
							G_TYPE_STRING);

		/**
		 * XfdashboardStylable::class-remove:
		 * @self: A #XfdashboardStylable
		 * @inClass: The class remove from @self
		 *
		 * This signal is emitted when the class @inClass, e.g. ".foo", was
		 * removed from @self.
		 *
		 * This signal is only emitted when the class @inClass was set at @self.
		 */
		XfdashboardStylableSignals[SIGNAL_CLASS_REMOVED]=
			g_signal_new("class-removed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardStylableInterface, class_removed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__STRING,
							G_TYPE_NONE,
							1,
							G_TYPE_STRING);

		/**
		 * XfdashboardStylable::pseudo-class-added:
		 * @self: A #XfdashboardStylable
		 * @inPseudoClass: The pseudo-class added to @self
		 *
		 * This signal is emitted when the pseudo-class @inPseudoClass, e.g.
		 * ":foo", was added to @self.
		 *
		 * This signal is only emitted when the psuedo-class @inPseudoClass
		 * added to @self was not set before. If the pseudo-class @inPseudoClass
		 * was already set, this signal will not be emitted again.
		 */
		XfdashboardStylableSignals[SIGNAL_PSEUDO_CLASS_ADDED]=
			g_signal_new("pseudo-class-added",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardStylableInterface, pseudo_class_added),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__STRING,
							G_TYPE_NONE,
							1,
							G_TYPE_STRING);

		/**
		 * XfdashboardStylable::pseudo-class-remove:
		 * @self: A #XfdashboardStylable
		 * @inPseudoClass: The pseudo-class removed from @self
		 *
		 * This signal is emitted when the pseudo-class @inPseudoClass, e.g.
		 * ":foo", was removed from @self.
		 *
		 * This signal is only emitted when the pseudo-class @inPseudoClass was
		 * set at @self.
		 */
		XfdashboardStylableSignals[SIGNAL_PSEUDO_CLASS_REMOVED]=
			g_signal_new("pseudo-class-removed",
							G_TYPE_FROM_INTERFACE(iface),
							G_SIGNAL_RUN_LAST,
							G_STRUCT_OFFSET(XfdashboardStylableInterface, pseudo_class_removed),
							NULL,
							NULL,
							g_cclosure_marshal_VOID__STRING,
							G_TYPE_NONE,
							1,
							G_TYPE_STRING);

		/* Define actions */
		/**
		 * XfdashboardStylable::add-classes:
		 * @self: A #XfdashboardStylable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: A comma-separated list of classes to add
		 * @inEvent: The #GdkEvent associated to this signal and action
		 *
		 * The ::add-classes signal is an action and when emitted it causes the
		 * actor at @self implementing the #XfdashboardStylable interface to
		 * add the classes provided as a comma-separated string from @inDetail.
		 * This list must not contain spaces.
		 *
		 * Note: This action can be used at key bindings.
		 */
		// TODO: XfdashboardStylableSignals[ACTION_ADD_CLASSES]=
			// TODO: g_signal_new("add-classes",
							// TODO: G_TYPE_FROM_INTERFACE(iface),
							// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
							// TODO: G_STRUCT_OFFSET(XfdashboardStylableInterface, add_classes),
							// TODO: g_signal_accumulator_true_handled,
							// TODO: NULL,
							// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_STRING_BOXED,
							// TODO: G_TYPE_BOOLEAN,
							// TODO: 4,
							// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
							// TODO: G_TYPE_STRING,
							// TODO: G_TYPE_STRING,
							// TODO: GDK_TYPE_EVENT);

		/**
		 * XfdashboardStylable::remove-classes:
		 * @self: A #XfdashboardStylable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: A comma-separated list of classes to remove
		 * @inEvent: The #GdkEvent associated to this signal and action
		 *
		 * The ::remove-classes signal is an action and when emitted it causes
		 * the actor at @self implementing the #XfdashboardStylable interface to
		 * remove the classes provided as a comma-separated string from
		 * @inDetail. This list must not contain spaces.
		 *
		 * Note: This action can be used at key bindings.
		 */
		// TODO: XfdashboardStylableSignals[ACTION_REMOVE_CLASSES]=
			// TODO: g_signal_new("remove-classes",
							// TODO: G_TYPE_FROM_INTERFACE(iface),
							// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
							// TODO: G_STRUCT_OFFSET(XfdashboardStylableInterface, remove_classes),
							// TODO: g_signal_accumulator_true_handled,
							// TODO: NULL,
							// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_STRING_BOXED,
							// TODO: G_TYPE_BOOLEAN,
							// TODO: 4,
							// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
							// TODO: G_TYPE_STRING,
							// TODO: G_TYPE_STRING,
							// TODO: GDK_TYPE_EVENT);

		/**
		 * XfdashboardStylable::toggle-classes:
		 * @self: A #XfdashboardStylable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: A comma-separated list of classes to add or remove
		 * @inEvent: The #GdkEvent associated to this signal and action
		 *
		 * The ::toggle-classes signal is an action and when emitted it causes
		 * the actor at @self implementing the #XfdashboardStylable interface to
		 * toggle the classes provided as a comma-separated string from
		 * @inDetail. Toggling classes means that they are remove if set at
		 * actor at @self or added if they are not set. This list must not
		 * contain spaces.
		 *
		 * Note: This action can be used at key bindings.
		 */
		// TODO: XfdashboardStylableSignals[ACTION_TOGGLE_CLASSES]=
			// TODO: g_signal_new("toggle-classes",
							// TODO: G_TYPE_FROM_INTERFACE(iface),
							// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
							// TODO: G_STRUCT_OFFSET(XfdashboardStylableInterface, toggle_classes),
							// TODO: g_signal_accumulator_true_handled,
							// TODO: NULL,
							// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_STRING_BOXED,
							// TODO: G_TYPE_BOOLEAN,
							// TODO: 4,
							// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
							// TODO: G_TYPE_STRING,
							// TODO: G_TYPE_STRING,
							// TODO: GDK_TYPE_EVENT);

		/**
		 * XfdashboardStylable::apply-classes:
		 * @self: A #XfdashboardStylable
		 * @inFocusable: The source #XfdashboardFocusable which send this signal
		 * @inAction: A string containing the action (that is this signal name)
		 * @inDetail: A comma-separated list of classes to add or remove
		 * @inEvent: The #GdkEvent associated to this signal and action
		 *
		 * The ::apply-classes signal is an action and when emitted it causes
		 * the actor at @self implementing the #XfdashboardStylable interface to
		 * add or remove the classes provided as a comma-separated string from
		 * @inDetail. All classes to remove must be prefixed with '-' (minus)
		 * in this comma-separated string and all classes with add should be
		 * prefixed with '+' (plus) but this i optional. This list must not
		 * contain spaces.
		 *
		 * Note: This action can be used at key bindings.
		 */
		// TODO: XfdashboardStylableSignals[ACTION_APPLY_CLASSES]=
			// TODO: g_signal_new("apply-classes",
							// TODO: G_TYPE_FROM_INTERFACE(iface),
							// TODO: G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION | G_SIGNAL_DETAILED,
							// TODO: G_STRUCT_OFFSET(XfdashboardStylableInterface, apply_classes),
							// TODO: g_signal_accumulator_true_handled,
							// TODO: NULL,
							// TODO: _xfdashboard_marshal_BOOLEAN__OBJECT_STRING_STRING_BOXED,
							// TODO: G_TYPE_BOOLEAN,
							// TODO: 4,
							// TODO: XFDASHBOARD_TYPE_FOCUSABLE,
							// TODO: G_TYPE_STRING,
							// TODO: G_TYPE_STRING,
							// TODO: GDK_TYPE_EVENT);

		/* Set flag that base initialization was done for this interface */
		initialized=TRUE;
	}
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_stylable_get_properties:
 * @self: A #XfdashboardStylable
 *
 * Retrieves a #GHashTable containing all stylable properties of stylable object
 * at @self or %NULL if the object is not stylable or has no stylable property.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (nullable) (transfer full): A #GHashTable containing all stylable
 *   properties or %NULL if is not stylable or has no stylable property
 */
GHashTable* xfdashboard_stylable_get_properties(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;
	GHashTable							*stylableProperties;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_stylable_properties)
	{
		/* Create hashtable to insert stylable properties at */
		stylableProperties=g_hash_table_new_full(g_str_hash,
													g_str_equal,
													g_free,
													(GDestroyNotify)g_param_spec_unref);

		/* Get stylable properties */
		iface->get_stylable_properties(self, stylableProperties);

		/* If hashtable is empty, destroy it and return NULL */
		if(g_hash_table_size(stylableProperties)==0)
		{
			g_hash_table_destroy(stylableProperties);
			stylableProperties=NULL;
		}

		/* Return hashtable with stylable properties */
		return(stylableProperties);
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "get_stylable_properties");
	return(NULL);
}

/**
 * xfdashboard_stylable_install_property:
 * @klass: A #GObjectClass implementing the #XfdashboardStylable interface
 * @inParamSpec: The property's parameter specification to register
 *
 * Registers the property's parameter specification at @inParamSpec of stylable
 * object class at @klass as stylable property.
 */
void xfdashboard_stylable_install_property(GObjectClass *klass, GParamSpec *inParamSpec)
{
	GParamSpec			*stylableParamSpec;
	const gchar			*paramName;
	GType				*interfaces;
	GType				*iter;
	guint				numberInterfaces;

	g_return_if_fail(G_IS_OBJECT_CLASS(klass));
	g_return_if_fail(G_IS_PARAM_SPEC(inParamSpec));
	g_return_if_fail(inParamSpec->flags & G_PARAM_WRITABLE);
	g_return_if_fail(!(inParamSpec->flags & G_PARAM_CONSTRUCT_ONLY));

	/* Check if object class implements this interface */
	iter=interfaces=g_type_interfaces(G_OBJECT_CLASS_TYPE(klass), &numberInterfaces);
	while(numberInterfaces && *iter!=XFDASHBOARD_TYPE_STYLABLE)
	{
		iter++;
		numberInterfaces--;
	}
	g_free(interfaces);

	if(numberInterfaces==0)
	{
		g_warning("Class '%s' does not implement interface '%s'",
					G_OBJECT_CLASS_NAME(klass),
					g_type_name(XFDASHBOARD_TYPE_STYLABLE));
		return;
	}

	/* Get name of param-spec */
	paramName=g_param_spec_get_name(inParamSpec);

	/* Create pool of themable properties if not available yet */
	if(!_xfdashboard_stylable_properties_pool)
	{
		_xfdashboard_stylable_properties_pool=g_param_spec_pool_new(FALSE);
	}

	/* Check if param-spec is already registered */
	if(g_param_spec_pool_lookup(_xfdashboard_stylable_properties_pool, paramName, G_OBJECT_CLASS_TYPE(klass), FALSE))
	{
		g_warning("Class '%s' already contains a stylable property '%s'",
					G_OBJECT_CLASS_NAME(klass),
					paramName);
		return;
	}

	/* Add param-spec to pool of themable properties */
	stylableParamSpec=g_param_spec_override(paramName, inParamSpec);
	g_param_spec_pool_insert(_xfdashboard_stylable_properties_pool, stylableParamSpec, G_OBJECT_CLASS_TYPE(klass));
	XFDASHBOARD_DEBUG(NULL, STYLE,
						"Registered stylable property '%s' for class '%s'",
						paramName,
						G_OBJECT_CLASS_NAME(klass));

	/* TODO: If first property add cache function? -> g_type_add_class_cache_func */
}

/**
 * xfdashboard_stylable_install_property_by_name:
 * @klass: A #GObjectClass implementing the #XfdashboardStylable interface
 * @inParamName: The property's name to register as stylable property
 *
 * Registers the property named @inParamName of stylable object class at @klass.
 * See xfdashboard_stylable_install_property().
 */
void xfdashboard_stylable_install_property_by_name(GObjectClass *klass, const gchar *inParamName)
{
	GParamSpec			*paramSpec;

	g_return_if_fail(G_IS_OBJECT_CLASS(klass));
	g_return_if_fail(inParamName && inParamName[0]);

	/* Find parameter specification for property name and register it as a
	 * stylable property.
	 */
	paramSpec=g_object_class_find_property(klass, inParamName);
	if(paramSpec) xfdashboard_stylable_install_property(klass, paramSpec);
		else
		{
			g_warning("Cannot register non-existent property '%s' of class '%s'",
						inParamName, G_OBJECT_CLASS_NAME(klass));
		}
}

/**
 * xfdashboard_stylable_get_name:
 * @self: A #XfdashboardStylable
 *
 * Retrieves the name of stylable object at @self or %NULL if no name is set.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (nullable) (transfer none): The name of stylable object or %NULL
 */
const gchar* xfdashboard_stylable_get_name(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_name)
	{
		return(iface->get_name(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "get_name");
	return(NULL);
}

/**
 * xfdashboard_stylable_get_parent:
 * @self: A #XfdashboardStylable
 *
 * Retrieves the stylable parent object from stylable object at @self or %NULL
 * if no stylable parent object was found.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (nullable) (transfer none): The stylable parent object or %NULL
 */
XfdashboardStylable* xfdashboard_stylable_get_parent(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_parent)
	{
		return(XFDASHBOARD_STYLABLE(iface->get_parent(self)));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "get_parent");
	return(NULL);
}

/**
 * xfdashboard_stylable_get_classes:
 * @self: A #XfdashboardStylable
 *
 * Retrieves the classes set at the stylable object at @self. If the object has
 * multiple classes set, each class is seperated with a dot. Only the first
 * class is not prefixed by a dot.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (nullable) (transfer none): A dot seperated string containing the
 *   list of CSS classes set
 */
const gchar* xfdashboard_stylable_get_classes(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_classes)
	{
		return(iface->get_classes(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "get_classes");
	return(NULL);
}

/**
 * xfdashboard_stylable_set_classes:
 * @self: A #XfdashboardStylable
 * @inClasses: The classes to set
 *
 * Replaces all currently set classes at the stylable object at @self with the
 * classes provided at @inClasses.
 *
 * If a single class should be set, @inClasses should only contain the class to
 * set but not prefixed by a dot, e.g. 'my-class'. Multiple classes must be
 * seperated by dots but the first class must not be prefixed with a dot, e.g.
 * 'my-class.my-second-class.my-third-class'.
 *
 * It will emit the signal #XfdashboardStylable::class-added for each class
 * which is new to the stylable object at @self and
 * #XfdashboardStylable::class-removed for each one removed.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 */
void xfdashboard_stylable_set_classes(XfdashboardStylable *self, const gchar *inClasses)
{
	XfdashboardStylableInterface		*iface;
	const gchar							*currentClasses;
	GSList								*addedClasses;
	GSList								*removedClasses;
	GSList								*iter;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Split new classes to set into lists of added classes and removed ones. */
	currentClasses=xfdashboard_stylable_get_classes(self);
	addedClasses=NULL;
	removedClasses=NULL;
	_xfdashboard_stylable_split_into_added_removed_lists(currentClasses,
															inClasses,
															".",
															&addedClasses,
															&removedClasses);

	/* Iterate through list of newly added classes and emit "class-added" signal
	 * for each new class.
	 */
	if(addedClasses)
	{
		for(iter=addedClasses; iter; iter=g_slist_next(iter))
		{
			g_signal_emit(self, XfdashboardStylableSignals[SIGNAL_CLASS_ADDED], 0, iter->data);
		}
		g_slist_free_full(addedClasses, g_free);
	}

	/* Iterate through list of removed classes and emit "class-removed" signal
	 * for each class removed.
	 */
	if(removedClasses)
	{
		for(iter=removedClasses; iter; iter=g_slist_next(iter))
		{
			g_signal_emit(self, XfdashboardStylableSignals[SIGNAL_CLASS_REMOVED], 0, iter->data);
		}
		g_slist_free_full(removedClasses, g_free);
	}

	/* Call virtual function */
	if(iface->set_classes)
	{
		iface->set_classes(self, inClasses);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "set_classes");
}

/**
 * xfdashboard_stylable_has_class:
 * @self: A #XfdashboardStylable
 * @inClass: The pseudo-class to check
 *
 * Determines if the class @inClass is set at the stylable object at @self.
 *
 * Returns: %TRUE if class is set or %FALSE if it is not set
 */
gboolean xfdashboard_stylable_has_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;
	gboolean		result;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), FALSE);
	g_return_val_if_fail(inClass && inClass[0], FALSE);

	result=FALSE;

	/* Get classes set at object and check if it has the expected one */
	classes=xfdashboard_stylable_get_classes(self);
	if(classes &&
		_xfdashboard_stylable_list_contains(inClass, -1, classes, '.'))
	{
		result=TRUE;
	}

	/* Return result */
	return(result);
}

/**
 * xfdashboard_stylable_add_class:
 * @self: A #XfdashboardStylable
 * @inClass: The class to add
 *
 * Adds the class @inClass to the stylable object at @self. This will invalidate
 * the object and force a recomputation of its style.
 */
void xfdashboard_stylable_add_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && inClass[0]);

	/* If class is already in list of classes do nothing otherwise set new value */
	classes=xfdashboard_stylable_get_classes(self);
	if(!classes ||
		!_xfdashboard_stylable_list_contains(inClass, -1, classes, '.'))
	{
		gchar					*newClasses;

		/* Create new temporary string by concatenating current classes
		 * and new class with dot separator. Set this new string representing
		 * list of classes.
		 */
		if(classes) newClasses=g_strconcat(classes, ".", inClass, NULL);
			else newClasses=g_strdup(inClass);

		xfdashboard_stylable_set_classes(self, newClasses);

		g_free(newClasses);
	}
}

/**
 * xfdashboard_stylable_remove_class:
 * @self: A #XfdashboardStylable
 * @inClass: The class to remove
 *
 * Removes the class @inClass to the stylable object at @self. This will
 * invalidate the object and force a recomputation of its style.
 */
void xfdashboard_stylable_remove_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && inClass[0]);

	/* If class is not in list of classes do nothing otherwise set new value */
	classes=xfdashboard_stylable_get_classes(self);
	if(classes &&
		_xfdashboard_stylable_list_contains(inClass, -1, classes, '.'))
	{
		gchar					**oldClasses, **iter;
		gchar					*newClasses, *newClassesTemp;

		/* Create new temporary string with all current classes separated by dot
		 * not matching class to remove. Set this new string representing list
		 * of classes.
		 */
		iter=oldClasses=g_strsplit(classes, ".", -1);
		newClasses=NULL;
		while(*iter)
		{
			if(!g_strcmp0(*iter, inClass))
			{
				iter++;
				continue;
			}

			if(newClasses)
			{
				newClassesTemp=g_strconcat(newClasses, ".", *iter, NULL);
				g_free(newClasses);
				newClasses=newClassesTemp;
			}
				else newClasses=g_strdup(*iter);

			iter++;
		}

		xfdashboard_stylable_set_classes(self, newClasses);

		g_strfreev(oldClasses);
		g_free(newClasses);
	}
}

/**
 * xfdashboard_stylable_get_pseudo_classes:
 * @self: A #XfdashboardStylable
 *
 * Retrieves the pseudo-classes set at the stylable object at @self. If the
 * object has multiple pseudo-classes set, each pseudo-class is seperated with
 * a colon. Only the first pseudo-class is not prefixed by a colon.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 *
 * Returns: (nullable) (transfer none): A colon seperated string containing the
 *   list of pseudo-classes set
 */
const gchar* xfdashboard_stylable_get_pseudo_classes(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), NULL);

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->get_pseudo_classes)
	{
		return(iface->get_pseudo_classes(self));
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "get_pseudo_classes");
	return(NULL);
}

/**
 * xfdashboard_stylable_set_pseudo_classes:
 * @self: A #XfdashboardStylable
 * @inClasses: The pseudo-classes to set
 *
 * Replaces all currently set pseudo-classes at the stylable object at @self
 * with the pseudo-classes provided at @inClasses.
 *
 * If a single pseudo-class should be set, @inClasses should only contain the
 * pseudo-class to set but not prefixed by a colon, e.g. 'my-pseudo-class'.
 * Multiple pseudo-classes must be seperated by colons but the first
 * pseudo-class must not be prefixed with a colon, e.g.
 * 'my-pseudo-class:my-second-pseudo-class:my-third-pseudo-class'.
 *
 * It will emit the signal #XfdashboardStylable::pseudo-class-added for each
 * pseudo-class which is new to the stylable object at @self and
 * #XfdashboardStylable::pseudo-class-removed for each one removed.
 *
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 */
void xfdashboard_stylable_set_pseudo_classes(XfdashboardStylable *self, const gchar *inClasses)
{
	XfdashboardStylableInterface		*iface;
	const gchar							*currentClasses;
	GSList								*addedClasses;
	GSList								*removedClasses;
	GSList								*iter;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Split new classes to set into lists of added classes and removed ones. */
	currentClasses=xfdashboard_stylable_get_pseudo_classes(self);
	addedClasses=NULL;
	removedClasses=NULL;
	_xfdashboard_stylable_split_into_added_removed_lists(currentClasses,
															inClasses,
															":",
															&addedClasses,
															&removedClasses);

	/* Iterate through list of newly added classes and emit "pseudo-class-added"
	 * signal for each new pseudo-class.
	 */
	if(addedClasses)
	{
		for(iter=addedClasses; iter; iter=g_slist_next(iter))
		{
			g_signal_emit(self, XfdashboardStylableSignals[SIGNAL_PSEUDO_CLASS_ADDED], 0, iter->data);
		}
		g_slist_free_full(addedClasses, g_free);
	}

	/* Iterate through list of removed classes and emit "pseudo-class-removed"
	 * signal for each pseudo-class removed.
	 */
	if(removedClasses)
	{
		for(iter=removedClasses; iter; iter=g_slist_next(iter))
		{
			g_signal_emit(self, XfdashboardStylableSignals[SIGNAL_PSEUDO_CLASS_REMOVED], 0, iter->data);
		}
		g_slist_free_full(removedClasses, g_free);
	}

	/* Call virtual function */
	if(iface->set_pseudo_classes)
	{
		iface->set_pseudo_classes(self, inClasses);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "set_pseudo_classes");
}

/**
 * xfdashboard_stylable_has_pseudo_class:
 * @self: A #XfdashboardStylable
 * @inClass: The pseudo-class to check
 *
 * Determines if the pseudo-class @inClass is set at the stylable object at
 * @self.
 *
 * Returns: %TRUE if pseudo-class is set or %FALSE if it is not set
 */
gboolean xfdashboard_stylable_has_pseudo_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;
	gboolean		result;

	g_return_val_if_fail(XFDASHBOARD_IS_STYLABLE(self), FALSE);
	g_return_val_if_fail(inClass && inClass[0], FALSE);

	result=FALSE;

	/* Get classes set at object and check if it has the expected one */
	classes=xfdashboard_stylable_get_pseudo_classes(self);
	if(classes &&
		_xfdashboard_stylable_list_contains(inClass, -1, classes, ':'))
	{
		result=TRUE;
	}

	/* Return result */
	return(result);
}

/**
 * xfdashboard_stylable_add_pseudo_class:
 * @self: A #XfdashboardStylable
 * @inClass: The pseudo-class to add
 *
 * Adds the pseudo-class @inClass to the stylable object at @self. This
 * will invalidate the object and force a recomputation of its style.
 */
void xfdashboard_stylable_add_pseudo_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && inClass[0]);

	/* If pesudo-class is already in list of pseudo-classes do nothing
	 * otherwise set new value.
	 */
	classes=xfdashboard_stylable_get_pseudo_classes(self);
	if(!classes ||
		!_xfdashboard_stylable_list_contains(inClass, -1, classes, ':'))
	{
		gchar					*newClasses;

		/* Create new temporary string by concatenating current pseudo-classes
		 * and new psuedo-class with colon separator. Set this new string
		 * representing list of pseudo-classes.
		 */
		if(classes) newClasses=g_strconcat(classes, ":", inClass, NULL);
			else newClasses=g_strdup(inClass);

		xfdashboard_stylable_set_pseudo_classes(self, newClasses);

		g_free(newClasses);
	}
}

/**
 * xfdashboard_stylable_remove_pseudo_class:
 * @self: A #XfdashboardStylable
 * @inClass: The pseudo-class to remove
 *
 * Removes the pseudo-class @inClass from the stylable object at @self. This
 * will invalidate the object and force a recomputation of its style.
 */
void xfdashboard_stylable_remove_pseudo_class(XfdashboardStylable *self, const gchar *inClass)
{
	const gchar		*classes;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));
	g_return_if_fail(inClass && inClass[0]);

	/* If pseudo-class is not in list of pseudo-classes do nothing
	 * otherwise set new value.
	 */
	classes=xfdashboard_stylable_get_pseudo_classes(self);
	if(classes &&
		_xfdashboard_stylable_list_contains(inClass, -1, classes, ':'))
	{
		gchar					**oldClasses, **iter;
		gchar					*newClasses, *newClassesTemp;

		/* Create new temporary string with all current pseudo-classes
		 * separated by colon not matching pseudo-class to remove.
		 * Set this new string representing list of pseudo-classes.
		 */
		iter=oldClasses=g_strsplit(classes, ":", -1);
		newClasses=NULL;
		while(*iter)
		{
			if(!g_strcmp0(*iter, inClass))
			{
				iter++;
				continue;
			}

			if(newClasses)
			{
				newClassesTemp=g_strconcat(newClasses, ":", *iter, NULL);
				g_free(newClasses);
				newClasses=newClassesTemp;
			}
				else newClasses=g_strdup(*iter);

			iter++;
		}

		xfdashboard_stylable_set_pseudo_classes(self, newClasses);

		g_strfreev(oldClasses);
		g_free(newClasses);
	}
}

/**
 * xfdashboard_stylable_invalidate:
 * @self: A #XfdashboardStylable
 *
 * Invalidates the stylable object at @self and forces a recomputation of its
 * style depending on the current theme.
 * 
 * Internally it calls the virtual function of this interface and prints a
 * warning if not implemented.
 */
void xfdashboard_stylable_invalidate(XfdashboardStylable *self)
{
	XfdashboardStylableInterface		*iface;

	g_return_if_fail(XFDASHBOARD_IS_STYLABLE(self));

	iface=XFDASHBOARD_STYLABLE_GET_IFACE(self);

	/* Call virtual function */
	if(iface->invalidate)
	{
		iface->invalidate(self);
		return;
	}

	/* If we get here the virtual function was not overridden */
	XFDASHBOARD_STYLABLE_WARN_NOT_IMPLEMENTED(self, "invalidate");
}
