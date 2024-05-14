/*
 * actor: Abstract base actor
 * 
 * Copyright 2012-2021 Stephan Haller <nomad@froevel.de>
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
 * SECTION:actor
 * @short_description: The base widget class for all other widgets
 * @include: libxfdashboard/libxfdashboard.h
 *
 * #XfdashboardActor is an abstract basic GTK+ widget class, providing an as
 * much as possible similar API as Clutter which should allow an easy migration
 * to GTK4. It also provides API functions not available in GTK4 (in this way).

 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfdashboard/actor.h>

#include <glib/gi18n-lib.h>

#include <libxfdashboard/core.h>
#include <libxfdashboard/stylable.h>
// TODO: #include <libxfdashboard/focusable.h>
// TODO: #include <libxfdashboard/animation.h>
#include <libxfdashboard/utils.h>
#include <libxfdashboard/debug.h>
#include <math.h>


/* Define this class in GObject system */
// TODO: static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface);
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface);

struct _XfdashboardActorPrivate
{
	/* Properties related */
	GtkSizeRequestMode				requestMode;

	// TODO: gboolean						canFocus;
	// TODO: gchar							*effects;
	// TODO: gboolean						visibility;

	/* Instance related */
	// TODO: gboolean						inDestruction;

	// TODO: GHashTable						*lastThemeStyleSet;
	// TODO: gboolean						forceStyleRevalidation;

	// TODO: gboolean						isFirstParent;

	// TODO: gboolean						firstTimeMapped;
	// TODO: XfdashboardAnimation			*firstTimeMappedAnimation;

	// TODO: GSList							*animations;

	// TODO: ClutterActorBox					*allocationTrackBox;

	// TODO: gboolean						disallowAllocationAnimation;
	// TODO: gboolean						doAllocationAnimation;
	// TODO: XfdashboardAnimation			*allocationAnimation;
	// TODO: ClutterActorBox					*allocationInitialBox;
	// TODO: ClutterActorBox					*allocationFinalBox;

	// TODO: gboolean						shouldVisible;
};

G_DEFINE_TYPE_WITH_CODE(XfdashboardActor,
						xfdashboard_actor,
						GTK_TYPE_WIDGET,
						G_ADD_PRIVATE(XfdashboardActor)
						// TODO: G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_FOCUSABLE, _xfdashboard_actor_focusable_iface_init)
						G_IMPLEMENT_INTERFACE(XFDASHBOARD_TYPE_STYLABLE, _xfdashboard_actor_stylable_iface_init))

/* Properties */
enum
{
	PROP_0,

	PROP_REQUEST_MODE,

	PROP_X_ALIGN,
	PROP_Y_ALIGN,

	PROP_X_EXPAND,
	PROP_Y_EXPAND,

	// TODO: PROP_CAN_FOCUS,
	// TODO: PROP_EFFECTS,
	// TODO: PROP_VISIBILITY,

	/* Overriden properties of interface: XfdashboardStylable */
	PROP_STYLE_CLASSES,
	PROP_STYLE_PSEUDO_CLASSES,

	PROP_LAST
};

static GParamSpec* XfdashboardActorProperties[PROP_LAST]={ 0, };


/* IMPLEMENTATION: Private variables and methods */
#define XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, vfunc)           \
	g_warning("Object of type %s does not implement required virtual function XfdashboardActor::%s", \
				G_OBJECT_TYPE_NAME(self), \
				vfunc);

// TODO: #define ALLOCATION_ANIMATION_SIGNAL		"move-resize"

// TODO: typedef struct _XfdashboardActorAnimationEntry		XfdashboardActorAnimationEntry;
// TODO: struct _XfdashboardActorAnimationEntry
// TODO: {
	// TODO: gboolean									inDestruction;
	// TODO: gchar										*signal;
	// TODO: XfdashboardAnimation						*animation;
// TODO: };

// TODO: #define XFDASHBOARD_ACTOR_PARAM_SPEC_REF		(_xfdashboard_actor_param_spec_ref_quark())

// TODO: static GParamSpecPool		*_xfdashboard_actor_stylable_properties_pool=NULL;


/* Quark declarations */
// TODO: static GQuark _xfdashboard_actor_param_spec_ref_quark(void)
// TODO: {
	// TODO: return(g_quark_from_static_string("xfdashboard-actor-param-spec-ref-quark"));
// TODO: }

/* The default implementation to determine minimum and natural widths */
static void _xfdashboard_actor_get_preferred_width(XfdashboardActor *self,
													gint inForHeight,
													gint *outMinWidth,
													gint *outNaturalWidth)
{
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForHeight>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Get parent class to use its virtual functions */
	widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

	/* Call measure function of GtkWidget to get minimum and natural sizes */
	if(widgetClass->measure)
	{
		widgetClass->measure(GTK_WIDGET(self),
								GTK_ORIENTATION_HORIZONTAL,
								inForHeight,
								&minimum,
								&natural,
								&minimumBaseline,
								&naturalBaseline);
	}

	/* Set minimum and natural sizes */
	if(outMinWidth) *outMinWidth=minimum;
	if(outNaturalWidth) *outNaturalWidth=natural;
}

/* The default implementation to determine minimum and natural heights */
static void _xfdashboard_actor_get_preferred_height(XfdashboardActor *self,
													gint inForWidth,
													gint *outMinHeight,
													gint *outNaturalHeight)
{
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForWidth>=-1);

	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Get parent class to use its virtual functions */
	widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

	/* Call measure function of GtkWidget to get minimum and natural sizes */
	if(widgetClass->measure)
	{
		widgetClass->measure(GTK_WIDGET(self),
								GTK_ORIENTATION_VERTICAL,
								inForWidth,
								&minimum,
								&natural,
								&minimumBaseline,
								&naturalBaseline);
	}

	/* Set minimum and natural sizes */
	if(outMinHeight) *outMinHeight=minimum;
	if(outNaturalHeight) *outNaturalHeight=natural;
}

/* Implementation of virtual function "get_request_mode" */
static GtkSizeRequestMode _xfdashboard_actor_get_request_mode(GtkWidget *inWidget)
{
	XfdashboardActor			*self;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inWidget), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	self=XFDASHBOARD_ACTOR(inWidget);

	/* Return request mode set at actor */
g_message("%s: widget=%s@%p => request-mode=%d (%s)",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(inWidget), inWidget,
			self->priv->requestMode,
			self->priv->requestMode==GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH ? "height-for-width" : "width-for-height");

	return(self->priv->requestMode);
}

// TODO: /* Free an animation entry */
// TODO: static void _xfdashboard_actor_animation_entry_free(XfdashboardActorAnimationEntry *inData)
// TODO: {
	// TODO: g_return_if_fail(inData);

	// TODO: /* Do not free anything if this entry is already in destruction */
	// TODO: if(inData->inDestruction) return;

	// TODO: /* Set flag that this data will be freed now as this function could
	 // TODO: * be called recursive (e.g. by other signal handlers) resulting
	 // TODO: * in double-free.
	 // TODO: */
	// TODO: inData->inDestruction=TRUE;

	// TODO: /* Release allocated resources */
	// TODO: if(inData->animation) g_object_unref(inData->animation);
	// TODO: if(inData->signal) g_free(inData->signal);
	// TODO: g_free(inData);
// TODO: }

// TODO: /* Free an animation entry called by dispose function */
// TODO: static void _xfdashboard_actor_animation_entry_free_dispose_callback(gpointer inData, gpointer inUserData)
// TODO: {
	// TODO: _xfdashboard_actor_animation_entry_free(inData);
// TODO: }

// TODO: /* Invalidate all stylable children recursively beginning at given actor */
// TODO: static void _xfdashboard_actor_invalidate_recursive(ClutterActor *inActor)
// TODO: {
	// TODO: ClutterActor			*child;
	// TODO: ClutterActorIter		actorIter;

	// TODO: g_return_if_fail(CLUTTER_IS_ACTOR(inActor));

	// TODO: /* If actor is stylable invalidate it to get its style recomputed */
	// TODO: if(XFDASHBOARD_IS_STYLABLE(inActor))
	// TODO: {
		// TODO: xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(inActor));
	// TODO: }

	// TODO: /* Recompute styles for all children recursively */
	// TODO: clutter_actor_iter_init(&actorIter, inActor);
	// TODO: while(clutter_actor_iter_next(&actorIter, &child))
	// TODO: {
		// TODO: /* Call ourselve recursive with child as top-level actor.
		 // TODO: * We return immediately if it has no children but invalidate child
		 // TODO: * before. If it has children it will first invalidated and will be
		 // TODO: * iterated over its children then. In both cases the child will
		 // TODO: * be invalidated.
		 // TODO: */
		// TODO: _xfdashboard_actor_invalidate_recursive(child);
	// TODO: }
// TODO: }

// TODO: /* Get parameter specification of stylable properties and add them to hashtable.
 // TODO: * If requested do it recursively over all parent classes.
 // TODO: */
// TODO: static void _xfdashboard_actor_hashtable_get_all_stylable_param_specs(GHashTable *ioHashtable, GObjectClass *inClass, gboolean inRecursive)
// TODO: {
	// TODO: GList						*paramSpecs, *entry;
	// TODO: GObjectClass				*parentClass;

	// TODO: /* Get list of all parameter specification registered for class */
	// TODO: paramSpecs=g_param_spec_pool_list_owned(_xfdashboard_actor_stylable_properties_pool, G_OBJECT_CLASS_TYPE(inClass));
	// TODO: for(entry=paramSpecs; entry; entry=g_list_next(entry))
	// TODO: {
		// TODO: GParamSpec				*paramSpec=G_PARAM_SPEC(entry->data);

		// TODO: /* Only add parameter specification which aren't already in hashtable */
		// TODO: if(paramSpec &&
			// TODO: !g_hash_table_lookup_extended(ioHashtable, g_param_spec_get_name(paramSpec), NULL, NULL))
		// TODO: {
			// TODO: g_hash_table_insert(ioHashtable,
									// TODO: g_strdup(g_param_spec_get_name(paramSpec)),
									// TODO: g_param_spec_ref(paramSpec));
		// TODO: }
	// TODO: }
	// TODO: g_list_free(paramSpecs);

	// TODO: /* Call us recursive for parent class if it exists and requested */
	// TODO: parentClass=g_type_class_peek_parent(inClass);
	// TODO: if(inRecursive && parentClass) _xfdashboard_actor_hashtable_get_all_stylable_param_specs(ioHashtable, parentClass, inRecursive);
// TODO: }

// TODO: /* Remove entries from hashtable whose key is a duplicate
 // TODO: * in other hashtable (given in user data)
 // TODO: */
// TODO: static gboolean _xfdashboard_actor_hashtable_is_duplicate_key(gpointer inKey,
																// TODO: gpointer inValue,
																// TODO: gpointer inUserData)
// TODO: {
	// TODO: GHashTable			*otherHashtable=(GHashTable*)inUserData;

	// TODO: return(g_hash_table_lookup_extended(otherHashtable, inKey, NULL, NULL));
// TODO: }

// TODO: /* 'created' animation has completed */
// TODO: static void _xfdashboard_actor_first_time_created_animation_done(XfdashboardAnimation *inAnimation,
																	// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardActor				*self;
	// TODO: XfdashboardActorPrivate			*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ANIMATION(inAnimation));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inUserData));

	// TODO: self=XFDASHBOARD_ACTOR(inUserData);
	// TODO: priv=self->priv;

	// TODO: /* Mark completed first-time animation as removed */
	// TODO: priv->firstTimeMappedAnimation=NULL;

	// TODO: /* Allow allocation animation again */
	// TODO: priv->disallowAllocationAnimation=FALSE;
// TODO: }

// TODO: /* Actor was mapped or unmapped */
// TODO: static void _xfdashboard_actor_on_mapped_changed(GObject *inObject,
													// TODO: GParamSpec *inSpec,
													// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardActor					*self;
	// TODO: XfdashboardActorPrivate				*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inObject));

	// TODO: self=XFDASHBOARD_ACTOR(inObject);
	// TODO: priv=self->priv;

	// TODO: /* If actor was mapped, invalidate styling and check for first-time animation */
	// TODO: if(clutter_actor_is_mapped(CLUTTER_ACTOR(self)))
	// TODO: {
		// TODO: /* Invalide styling to get it recomputed if actor was mapped */
		// TODO: xfdashboard_stylable_invalidate(XFDASHBOARD_STYLABLE(self));

		// TODO: /* If actor was mapped for the first time then check if an animation
		 // TODO: * should be created and run.
		 // TODO: */
		// TODO: if(!priv->firstTimeMapped)
		// TODO: {
			// TODO: XfdashboardAnimationValue	**initials;
			// TODO: XfdashboardAnimationValue	**finals;
			// TODO: ClutterActorBox				finalBox={ 0, };

			// TODO: g_assert(!priv->firstTimeMappedAnimation);

			// TODO: /* Set flag that first-time visible happened at this actor */
			// TODO: priv->firstTimeMapped=TRUE;

			// TODO: /* If an animation for "created" signal exists, then set up animation */
			// TODO: if(xfdashboard_animation_has_animation(self, "created"))
			// TODO: {
				// TODO: /* Set up default initial values for animation */
				// TODO: initials=xfdashboard_animation_defaults_new(4,
															// TODO: "x", G_TYPE_FLOAT, 0.0f,
															// TODO: "y", G_TYPE_FLOAT, 0.0f,
															// TODO: "width", G_TYPE_FLOAT, 0.0f,
															// TODO: "height", G_TYPE_FLOAT, 0.0f);

				// TODO: /* Set up default final values for animation */
				// TODO: xfdashboard_actor_get_allocation_box(self, &finalBox);
				// TODO: finals=xfdashboard_animation_defaults_new(4,
															// TODO: "x", G_TYPE_FLOAT, finalBox.x1,
															// TODO: "y", G_TYPE_FLOAT, finalBox.y1,
															// TODO: "width", G_TYPE_FLOAT, clutter_actor_box_get_width(&finalBox),
															// TODO: "height", G_TYPE_FLOAT, clutter_actor_box_get_height(&finalBox));

				// TODO: /* Lookup animation for create signal and set up values for allocation */
				// TODO: priv->firstTimeMappedAnimation=xfdashboard_animation_new_with_values(self, "created", 0, initials, finals);

				// TODO: /* Free default initial and final values */
				// TODO: xfdashboard_animation_defaults_free(initials);
				// TODO: xfdashboard_animation_defaults_free(finals);

				// TODO: /* Run animation if found */
				// TODO: if(!priv->firstTimeMappedAnimation ||
					// TODO: !xfdashboard_animation_get_id(priv->firstTimeMappedAnimation) ||
					// TODO: xfdashboard_animation_is_empty(priv->firstTimeMappedAnimation))
				// TODO: {
					// TODO: /* Empty or invalid animation, so release allocated resources and return */
					// TODO: if(priv->firstTimeMappedAnimation) g_object_unref(priv->firstTimeMappedAnimation);
					// TODO: priv->firstTimeMappedAnimation=NULL;

					// TODO: return;
				// TODO: }

				// TODO: /* Disallow allocation animation if not set in 'created' animation */
				// TODO: priv->disallowAllocationAnimation=TRUE;

				// TODO: /* Start animation */
				// TODO: g_signal_connect_after(priv->firstTimeMappedAnimation, "animation-done", G_CALLBACK(_xfdashboard_actor_first_time_created_animation_done), self);
				// TODO: xfdashboard_animation_run(priv->firstTimeMappedAnimation);
				// TODO: XFDASHBOARD_DEBUG(self, ANIMATION,
										// TODO: "Found and starting animation '%s' for created signal at actor %s",
										// TODO: xfdashboard_animation_get_id(priv->firstTimeMappedAnimation),
										// TODO: G_OBJECT_TYPE_NAME(self));
			// TODO: }
		// TODO: }
	// TODO: }
// TODO: }

// TODO: /* Update effects of actor with string of list of effect IDs */
// TODO: static void _xfdashboard_actor_update_effects(XfdashboardActor *self, const gchar *inEffects)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;
	// TODO: XfdashboardTheme			*theme;
	// TODO: XfdashboardThemeEffects		*themeEffects;
	// TODO: gchar						**effectIDs;
	// TODO: gchar						**iter;
	// TODO: gchar						*effectsList;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;
	// TODO: effectIDs=NULL;
	// TODO: effectsList=NULL;

	// TODO: /* Get theme effect instance which is needed to create effect objects.
	 // TODO: * Also take a reference on theme effect instance as it needs to be alive
	 // TODO: * while iterating through list of effect IDs and creating these effects.
	 // TODO: */
	// TODO: theme=xfdashboard_core_get_theme(NULL);

	// TODO: themeEffects=xfdashboard_theme_get_effects(theme);
	// TODO: g_object_ref(themeEffects);

	// TODO: /* Get array of effect ID to create */
	// TODO: if(inEffects) effectIDs=xfdashboard_split_string(inEffects, " \t\r\n");

	// TODO: /* Remove all effects from actor */
	// TODO: clutter_actor_clear_effects(CLUTTER_ACTOR(self));

	// TODO: /* Create effects by their ID, add them to actor and
	 // TODO: * build result string with new list of effect IDs
	 // TODO: */
	// TODO: iter=effectIDs;
	// TODO: while(iter && *iter)
	// TODO: {
		// TODO: ClutterEffect			*effect;

		// TODO: /* Create effect and if it was created successfully
		 // TODO: * add it to actor and update final string with list
		 // TODO: * of effect IDs.
		 // TODO: */
		// TODO: effect=xfdashboard_theme_effects_create_effect(themeEffects, *iter);
		// TODO: if(effect)
		// TODO: {
			// TODO: clutter_actor_add_effect(CLUTTER_ACTOR(self), effect);

			// TODO: if(effectsList)
			// TODO: {
				// TODO: gchar			*tempEffectsList;

				// TODO: tempEffectsList=g_strconcat(effectsList, " ", *iter, NULL);
				// TODO: g_free(effectsList);
				// TODO: effectsList=tempEffectsList;
			// TODO: }
				// TODO: else effectsList=g_strdup(*iter);
		// TODO: }

		// TODO: /* Continue with next ID */
		// TODO: iter++;
	// TODO: }

	// TODO: /* Set new string with list of effects */
	// TODO: if(priv->effects) g_free(priv->effects);
	// TODO: priv->effects=g_strdup(effectsList);

	// TODO: /* Release allocated resources */
	// TODO: if(effectsList) g_free(effectsList);
	// TODO: if(effectIDs) g_strfreev(effectIDs);
	// TODO: g_object_unref(themeEffects);
// TODO: }

// TODO: /* Check if actor should be visible */
// TODO: static gboolean _xfdashboard_actor_can_be_visible(XfdashboardActor *self)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	// TODO: priv=self->priv;

	// TODO: /* If actor has requested to be visible and visibility is allowed,
	 // TODO: * then return TRUE for actor being visible. Otherwise it should
	 // TODO: * not visible but hidden, so return FALSE.
	 // TODO: */
	// TODO: if(priv->shouldVisible==TRUE && priv->visibility==TRUE) return(TRUE);
	// TODO: return(FALSE);
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardFocusable */

// TODO: /* Check if actor can get focus */
// TODO: static gboolean _xfdashboard_actor_focusable_can_focus(XfdashboardFocusable *inFocusable)
// TODO: {
	// TODO: XfdashboardActor			*self;
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_FOCUSABLE(inFocusable), FALSE);
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inFocusable), FALSE);

	// TODO: self=XFDASHBOARD_ACTOR(inFocusable);
	// TODO: priv=self->priv;

	// TODO: /* This actor can only be focused if it is mapped, visible and reactive */
	// TODO: if(priv->canFocus &&
		// TODO: clutter_actor_is_mapped(CLUTTER_ACTOR(self)) &&
		// TODO: clutter_actor_is_visible(CLUTTER_ACTOR(self)) &&
		// TODO: clutter_actor_get_reactive(CLUTTER_ACTOR(self)))
	// TODO: {
		// TODO: return(TRUE);
	// TODO: }

	// TODO: /* If we get here this actor does not fulfill the requirements to get focus */
	// TODO: return(FALSE);
// TODO: }

// TODO: /* Interface initialization
 // TODO: * Set up default functions
 // TODO: */
// TODO: static void _xfdashboard_actor_focusable_iface_init(XfdashboardFocusableInterface *iface)
// TODO: {
	// TODO: iface->can_focus=_xfdashboard_actor_focusable_can_focus;
// TODO: }


/* IMPLEMENTATION: Interface XfdashboardStylable */

/* Interface initialization
 * Set up default functions
 */
static void _xfdashboard_actor_stylable_iface_init(XfdashboardStylableInterface *iface)
{
}


/* IMPLEMENTATION: Interface UNKNOWN */
// TODO: Which interface is handled here? Replace "UNKNOWN" with interface name

// TODO: /* Animation has completed, so remove from list */
// TODO: static void _xfdashboard_actor_animation_done(XfdashboardAnimation *inAnimation,
												// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardActor				*self;
	// TODO: XfdashboardActorPrivate			*priv;
	// TODO: GSList							*iter;
	// TODO: XfdashboardActorAnimationEntry	*data;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ANIMATION(inAnimation));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inUserData));

	// TODO: self=XFDASHBOARD_ACTOR(inUserData);
	// TODO: priv=self->priv;

	// TODO: /* Lookup animation done in list of animation and remove animation entry */
	// TODO: for(iter=priv->animations; iter; )
	// TODO: {
		// TODO: GSList						*currentIter;

		// TODO: /* As we might remove an entry from list, remember current iterator
		 // TODO: * and move real iterator to next entry now.
		 // TODO: */
		// TODO: currentIter=iter;
		// TODO: iter=g_slist_next(iter);

		// TODO: /* Get animation entry at iterator */
		// TODO: data=(XfdashboardActorAnimationEntry*)currentIter->data;
		// TODO: if(!data) continue;

		// TODO: /* Check if animation entry matches the animation done */
		// TODO: if(data->animation==inAnimation)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, ANIMATION,
									// TODO: "Removing stopped animation '%s'",
									// TODO: xfdashboard_animation_get_id(data->animation));

			// TODO: /* Remove entry from list, but set pointer to animation in entry
			 // TODO: * to NULL to avoid unreffing an already disposed or finalized
			 // TODO: * object instance.
			 // TODO: */
			// TODO: priv->animations=g_slist_remove_link(priv->animations, currentIter);

			// TODO: if(!data->inDestruction) data->animation=NULL;
			// TODO: _xfdashboard_actor_animation_entry_free(data);
			// TODO: g_slist_free_1(currentIter);
		// TODO: }
	// TODO: }
// TODO: }

// TODO: /* Remove animations for signal and (pseudo-)class */
// TODO: static void _xfdashboard_actor_remove_animation(XfdashboardActor *self,
												// TODO: const gchar *inAnimationSignal)
// TODO: {
	// TODO: XfdashboardActorPrivate			*priv;
	// TODO: GSList							*iter;
	// TODO: XfdashboardActorAnimationEntry	*data;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	// TODO: g_return_if_fail(inAnimationSignal && *inAnimationSignal);

	// TODO: priv=self->priv;

	// TODO: /* Iterate through list of animation and lookup animation for signal. If an
	 // TODO: * animation is found, stop it. It will be remove from list of animations
	 // TODO: * automatically.
	 // TODO: */
	// TODO: for(iter=priv->animations; iter; iter=g_slist_next(iter))
	// TODO: {
		// TODO: /* Get animation entry at iterator */
		// TODO: data=(XfdashboardActorAnimationEntry*)iter->data;
		// TODO: if(!data) continue;

		// TODO: /* Check if animation entry matches the signal to lookup */
		// TODO: if(g_strcmp0(data->signal, inAnimationSignal)==0)
		// TODO: {
			// TODO: XFDASHBOARD_DEBUG(self, ANIMATION,
									// TODO: "Stopping and removing animation '%s' for signal '%s'",
									// TODO: xfdashboard_animation_get_id(data->animation),
									// TODO: inAnimationSignal);

			// TODO: /* Stop animation by unreffing object instance which calls the
			 // TODO: * done callback _xfdashboard_actor_animation_done() of animation.
			 // TODO: */
			// TODO: g_object_unref(data->animation);
		// TODO: }
	// TODO: }
// TODO: }

// TODO: /* Lookup animations for signal and (pseudo-)class and run animation at actor */
// TODO: static XfdashboardAnimation* _xfdashboard_actor_add_animation(XfdashboardActor *self,
																// TODO: const gchar *inAnimationSignal)
// TODO: {
	// TODO: XfdashboardActorPrivate			*priv;
	// TODO: XfdashboardAnimation			*animation;
	// TODO: XfdashboardActorAnimationEntry	*data;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);
	// TODO: g_return_val_if_fail(inAnimationSignal && *inAnimationSignal, NULL);

	// TODO: priv=self->priv;

	// TODO: /* Do not lookup and add animations if actor is in destruction now */
	// TODO: if(priv->inDestruction) return(NULL);

	// TODO: /* Lookup animation for signal-(pseudo-)class combination and if any found
	 // TODO: * (i.e. has an ID) add it to list of animations of actor and run it.
	 // TODO: */
	// TODO: animation=xfdashboard_animation_new(XFDASHBOARD_ACTOR(self), inAnimationSignal, 0);
	// TODO: if(!animation ||
		// TODO: xfdashboard_animation_is_empty(animation))
	// TODO: {
		// TODO: /* Release animation and return NULL */
		// TODO: if(animation) g_object_unref(animation);
		// TODO: return(NULL);
	// TODO: }

	// TODO: /* Check for duplicate animation */
	// TODO: if(clutter_actor_get_transition(CLUTTER_ACTOR(self), xfdashboard_animation_get_id(animation)))
	// TODO: {
		// TODO: XFDASHBOARD_DEBUG(self, ANIMATION,
								// TODO: "Duplicate animation found for signal '%s'",
								// TODO: inAnimationSignal);

		// TODO: /* Release animation and return NULL */
		// TODO: g_object_unref(animation);
		// TODO: return(NULL);
	// TODO: }

	// TODO: /* Create animation entry data and add to list of animations */
	// TODO: data=g_new0(XfdashboardActorAnimationEntry, 1);
	// TODO: if(!data)
	// TODO: {
		// TODO: g_critical("Cannot allocate memory for animation entry for animation '%s' with signal '%s'",
					// TODO: xfdashboard_animation_get_id(animation),
					// TODO: inAnimationSignal);

		// TODO: /* Release animation and return NULL */
		// TODO: g_object_unref(animation);
		// TODO: return(NULL);
	// TODO: }

	// TODO: data->signal=g_strdup(inAnimationSignal);
	// TODO: data->animation=animation;

	// TODO: priv->animations=g_slist_prepend(priv->animations, data);

	// TODO: /* Start animation */
	// TODO: g_signal_connect_after(animation, "animation-done", G_CALLBACK(_xfdashboard_actor_animation_done), self);
	// TODO: xfdashboard_animation_run(animation);
	// TODO: XFDASHBOARD_DEBUG(self, ANIMATION,
							// TODO: "Found and starting animation '%s' for signal '%s'",
							// TODO: xfdashboard_animation_get_id(animation),
							// TODO: inAnimationSignal);

	// TODO: return(animation);
// TODO: }

// TODO: /* Signal handler for "class-added" signal of stylable interface */
// TODO: static void _xfdashboard_actor_stylable_class_added(XfdashboardStylable *inStylable, const gchar *inClass)
// TODO: {
	// TODO: gchar			*animationSignal;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inStylable));

	// TODO: /* Remove any animation that was added when this class was removed */
	// TODO: animationSignal=g_strdup_printf("class-removed:%s", inClass);
	// TODO: _xfdashboard_actor_remove_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);

	// TODO: /* Create animation for this class added */
	// TODO: animationSignal=g_strdup_printf("class-added:%s", inClass);
	// TODO: _xfdashboard_actor_add_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);
// TODO: }

// TODO: /* Signal handler for "class-removed" signal of stylable interface */
// TODO: static void _xfdashboard_actor_stylable_class_removed(XfdashboardStylable *inStylable, const gchar *inClass)
// TODO: {
	// TODO: gchar			*animationSignal;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inStylable));

	// TODO: /* Remove any animation that was added when this class was added */
	// TODO: animationSignal=g_strdup_printf("class-added:%s", inClass);
	// TODO: _xfdashboard_actor_remove_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);

	// TODO: /* Create animation for this class removed */
	// TODO: animationSignal=g_strdup_printf("class-removed:%s", inClass);
	// TODO: _xfdashboard_actor_add_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);
// TODO: }

// TODO: /* Signal handler for "pseudo-class-added" signal of stylable interface */
// TODO: static void _xfdashboard_actor_stylable_pseudo_class_added(XfdashboardStylable *inStylable, const gchar *inClass)
// TODO: {
	// TODO: gchar			*animationSignal;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inStylable));

	// TODO: /* Remove any animation that was added when this pseudo-class was removed */
	// TODO: animationSignal=g_strdup_printf("pseudo-class-removed:%s", inClass);
	// TODO: _xfdashboard_actor_remove_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);

	// TODO: /* Create animation for this pseudo-class added */
	// TODO: animationSignal=g_strdup_printf("pseudo-class-added:%s", inClass);
	// TODO: _xfdashboard_actor_add_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);
// TODO: }

// TODO: /* Signal handler for "pseudo-class-removed" signal of stylable interface */
// TODO: static void _xfdashboard_actor_stylable_pseudo_class_removed(XfdashboardStylable *inStylable, const gchar *inClass)
// TODO: {
	// TODO: gchar			*animationSignal;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inStylable));

	// TODO: /* Remove any animation that was added when this pseudo-class was added */
	// TODO: animationSignal=g_strdup_printf("pseudo-class-added:%s", inClass);
	// TODO: _xfdashboard_actor_remove_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);

	// TODO: /* Create animation for this pseudo-class removed */
	// TODO: animationSignal=g_strdup_printf("pseudo-class-removed:%s", inClass);
	// TODO: _xfdashboard_actor_add_animation(XFDASHBOARD_ACTOR(inStylable), animationSignal);
	// TODO: g_free(animationSignal);
// TODO: }


/* IMPLEMENTATION: GtkWidget */


/* Implementation of virtual function "measure" */
static void _xfdashboard_actor_measure(GtkWidget *inWidget,
										GtkOrientation inOrientation,
										gint inForSize,
										gint *outMinimumSize,
										gint *outNaturalSize,
										gint *outMinimumBaseline,
										gint *outNaturalBaseline)
{
	XfdashboardActor			*self;
	XfdashboardActorClass		*klass;
	GtkWidgetClass				*widgetClass;
	gint						minimum;
	gint						natural;
	gint						minimumBaseline;
	gint						naturalBaseline;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inForSize>=-1);

	self=XFDASHBOARD_ACTOR(inWidget);
	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;
	minimumBaseline=-1;
	naturalBaseline=-1;

	/* Depending on orientation call get_preferred_width or get_preferred_height
	 * to retrieve the minimum and natural sizes of opposite site for requested
	 * size in given orientation.
	 */
	if(inOrientation==GTK_ORIENTATION_HORIZONTAL && klass->get_preferred_height)
	{
		klass->get_preferred_height(self, inForSize, &minimum, &natural);
	}
		else if(inOrientation==GTK_ORIENTATION_VERTICAL && klass->get_preferred_width)
		{
			klass->get_preferred_width(self, inForSize, &minimum, &natural);
		}
		else
		{
			/* Get parent class to use its virtual functions because this class
			 * does not provide get_preferred_width and get_preferred_height
			 * virtual function.
			 */
			widgetClass=GTK_WIDGET_CLASS(xfdashboard_actor_parent_class);

			/* Call measure function of GtkWidget to get minimum and natural sizes */
			widgetClass->measure(inWidget,
									inOrientation,
									inForSize,
									&minimum,
									&natural,
									&minimumBaseline,
									&naturalBaseline);
		}

g_message("%s: widget=%s@%p, orientation=%s, for-size=%d => min=%d, natural=%d",
			__FUNCTION__,
			G_OBJECT_TYPE_NAME(inWidget), inWidget,
			inOrientation==GTK_ORIENTATION_HORIZONTAL ? "horizontal" : "vertical",
			inForSize,
			minimum,
			natural);

	/* Set minimum and natural sizes */
	if(outMinimumSize) *outMinimumSize=minimum;
	if(outNaturalSize) *outNaturalSize=natural;
	if(outMinimumBaseline) *outMinimumBaseline=minimumBaseline;
	if(outNaturalBaseline) *outNaturalBaseline=naturalBaseline;

}

/* Allocate position and size of children */
// TODO: remove macro in next line and any use of this macro, e.g. #if's
#define XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION 0

static void _xfdashboard_actor_size_allocate(GtkWidget *inWidget,
												gint inWidth,
												gint inHeight,
												gint inBaseline)
{
	GtkWidget							*child;
	GtkAllocation						childAllocation;
	GtkRequisition						childMinSize, childNaturalSize;
	gint								baseline;
	graphene_rect_t						childBounds;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(inWidget));
	g_return_if_fail(inWidth>=0);
	g_return_if_fail(inHeight>=0);
	g_return_if_fail(inBaseline>=-1);

#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
	g_message("%s [%s@%p]: BEGIN -- actor %s@%p, width=%d, height=%d, baseline=%d",
				__FUNCTION__,
				G_OBJECT_TYPE_NAME(inWidget), inWidget,
				G_OBJECT_TYPE_NAME(inWidget), inWidget,
				inWidth, inHeight, inBaseline);
#endif

	/* Iterate through children and set their allocation */
	for(child=gtk_widget_get_first_child(inWidget); child; child=gtk_widget_get_next_sibling(child))
	{

#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child);
#endif

		/* Skip hidden widgets */
		if(!gtk_widget_get_visible(child)) continue;

		/* Get position from allocation and the preferred size */
		if(!gtk_widget_compute_bounds(child, inWidget, &childBounds))
		{
			graphene_rect_init(&childBounds, 0, 0, gtk_widget_get_width(child), gtk_widget_get_height(child));
#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p -> gtk_widget_compute_bounds() FAILED!",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child);
#endif
		}

		gtk_widget_get_preferred_size(child, &childMinSize, &childNaturalSize);

#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p -> child-bounds=[%.2f, %.2f] x [%.2f, %.2f] ==> min=[%dx%d], natural=[%dx%d]",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child,
					childBounds.origin.x, childBounds.origin.y, childBounds.size.width, childBounds.size.height,
					childMinSize.width, childMinSize.height,
					childNaturalSize.width, childNaturalSize.height);
#endif

		/* GTK+4 ensures a minimum allocation of 0x0. So if we get such
		 * an allocation from the child we interpret this that the child
		 * has no allocation at all and we use the preferred minimum
		 * size of child we have got by gtk_widget_get_preferred_size().
		 */
		if(childBounds.size.width<=0 && childBounds.size.height<=0)
		{
			childBounds.size.width=MIN(childNaturalSize.width, inWidth-childBounds.origin.x);
			childBounds.size.width=MAX(childBounds.size.width, childMinSize.width);
			childBounds.size.width=MAX(childBounds.size.width, 0);

			childBounds.size.height=MIN(childNaturalSize.height, inHeight-childBounds.origin.y);
			childBounds.size.height=MAX(childBounds.size.height, childMinSize.height);
			childBounds.size.height=MAX(childBounds.size.height, 0);
		}

		/* Respect expand flags */
		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_HORIZONTAL))
		{
			childBounds.size.width=inWidth-childBounds.origin.x;
#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p, expand=orizontal -> new-width=%d",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child,
					childBounds.size.width);
#endif
		}

		if(gtk_widget_compute_expand(child, GTK_ORIENTATION_VERTICAL))
		{
			childBounds.size.height=inHeight-childBounds.origin.y;
#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p, expand=vertical -> new-height=%d",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child,
					childBounds.size.height);
#endif
		}

		/* Apply child's (new) allocation */
#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
		g_message("%s [%s@%p]: child %s@%p -> new-allocation=[%d,%d] x [%d,%d]",
					__FUNCTION__,
					G_OBJECT_TYPE_NAME(inWidget), inWidget,
					G_OBJECT_TYPE_NAME(child), child,
					childBounds.origin.x, childBounds.origin.y, childBounds.size.width, childBounds.size.height);
#endif

		baseline=gtk_widget_get_baseline(child);

		childAllocation.x=childBounds.origin.x;
		childAllocation.y=childBounds.origin.y;
		childAllocation.width=childBounds.size.width;
		childAllocation.height=childBounds.size.height;

		gtk_widget_size_allocate(child, &childAllocation, baseline);
	}

#if XFDASHBOARD_CONTAINER_DEBUG_ALLOCATION!=0
	g_message("%s [%s@%p]: END -- actor %s@%p",
				__FUNCTION__,
				G_OBJECT_TYPE_NAME(inWidget), inWidget,
				G_OBJECT_TYPE_NAME(inWidget), inWidget);
#endif
}

// TODO: /* Allocation animation ended */
// TODO: static void _xfdashboard_actor_on_allocation_animation_done(XfdashboardAnimation *inAnimation,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardActor				*self;
	// TODO: XfdashboardActorPrivate			*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ANIMATION(inAnimation));
	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inUserData));

	// TODO: self=XFDASHBOARD_ACTOR(inUserData);
	// TODO: priv=self->priv;

	// TODO: /* Release allocated resources */
	// TODO: priv->allocationAnimation=NULL;
// TODO: }

// TODO: /* Actor's allocation changed */
// TODO: static void _xfdashboard_actor_on_allocation_changed(ClutterActor *inActor,
														// TODO: const ClutterActorBox *inAllocationBox,
														// TODO: ClutterAllocationFlags inFlags,
														// TODO: gpointer inUserData)
// TODO: {
	// TODO: XfdashboardActor				*self;
	// TODO: XfdashboardActorPrivate			*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));
	// TODO: g_return_if_fail(inAllocationBox);

	// TODO: self=XFDASHBOARD_ACTOR(inActor);
	// TODO: priv=self->priv;

	// TODO: /* Track allocation changes */
	// TODO: if(G_LIKELY(priv->allocationTrackBox))
	// TODO: {
		// TODO: priv->allocationTrackBox->x1=inAllocationBox->x1;
		// TODO: priv->allocationTrackBox->x2=inAllocationBox->x2;
		// TODO: priv->allocationTrackBox->y1=inAllocationBox->y1;
		// TODO: priv->allocationTrackBox->y2=inAllocationBox->y2;
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: priv->allocationTrackBox=clutter_actor_box_copy(inAllocationBox);
		// TODO: }

		// TODO: /* Check if allocation animation was requested explicitly */
	// TODO: if(priv->doAllocationAnimation &&
		// TODO: !priv->disallowAllocationAnimation)
	// TODO: {
		// TODO: XfdashboardAnimation		*animation;
		// TODO: XfdashboardAnimationValue	**initials;
		// TODO: XfdashboardAnimationValue	**finals;

		// TODO: /* Stop currently running animation if any */
		// TODO: if(priv->allocationAnimation)
		// TODO: {
			// TODO: /* Stop animation */
			// TODO: g_object_unref(priv->allocationAnimation);
		// TODO: }

		// TODO: /* Set up default initial values for animation */
		// TODO: g_assert(priv->allocationInitialBox!=NULL);
		// TODO: initials=xfdashboard_animation_defaults_new(4,
													// TODO: "x", G_TYPE_FLOAT, priv->allocationInitialBox->x1,
													// TODO: "y", G_TYPE_FLOAT, priv->allocationInitialBox->y1,
													// TODO: "width", G_TYPE_FLOAT, clutter_actor_box_get_width(priv->allocationInitialBox),
													// TODO: "height", G_TYPE_FLOAT, clutter_actor_box_get_height(priv->allocationInitialBox));

		// TODO: /* Set up default final values for animation */
		// TODO: finals=xfdashboard_animation_defaults_new(4,
													// TODO: "x", G_TYPE_FLOAT, inAllocationBox->x1,
													// TODO: "y", G_TYPE_FLOAT, inAllocationBox->y1,
													// TODO: "width", G_TYPE_FLOAT, clutter_actor_box_get_width(inAllocationBox),
													// TODO: "height", G_TYPE_FLOAT, clutter_actor_box_get_height(inAllocationBox));

		// TODO: /* Create and start animation */
		// TODO: animation=xfdashboard_animation_new_with_values(self,
														// TODO: ALLOCATION_ANIMATION_SIGNAL,
														// TODO: 0,
														// TODO: initials,
														// TODO: finals);
		// TODO: if(animation)
		// TODO: {
			// TODO: /* If animation is not empty, start it now */
			// TODO: if(!xfdashboard_animation_is_empty(animation))
			// TODO: {
				// TODO: /* Remember the allocation animation */
				// TODO: priv->allocationAnimation=animation;

				// TODO: /* Start animation */
				// TODO: g_signal_connect_after(animation,
										// TODO: "animation-done",
										// TODO: G_CALLBACK(_xfdashboard_actor_on_allocation_animation_done),
										// TODO: inActor);
				// TODO: xfdashboard_animation_run(priv->allocationAnimation);

				// TODO: /* Take an extra reference on animation to keep it alive
				 // TODO: * when it is unreferenced later this function.
				 // TODO: */
				// TODO: g_object_ref(priv->allocationAnimation);
			// TODO: }

			// TODO: /* Unreference animation, so it will either be disposed
			 // TODO: * because it was empty or it will survive because it
			 // TODO: * was started and an extra reference was taken.
			 // TODO: */
			// TODO: g_object_unref(animation);
		// TODO: }

		// TODO: /* Free default initial and final values */
		// TODO: xfdashboard_animation_defaults_free(initials);
		// TODO: xfdashboard_animation_defaults_free(finals);
	// TODO: }

	// TODO: /* Unset flag indicating an allocation animation was requested,
	 // TODO: * as it was handled now or prevented if disallowed.
	 // TODO: */
	// TODO: priv->doAllocationAnimation=FALSE;
// TODO: }

// TODO: /* Pointer left actor */
// TODO: static gboolean _xfdashboard_actor_leave_event(ClutterActor *inActor, ClutterCrossingEvent *inEvent)
// TODO: {
	// TODO: XfdashboardActor		*self;
	// TODO: ClutterActorClass		*parentClass;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inActor), CLUTTER_EVENT_PROPAGATE);

	// TODO: self=XFDASHBOARD_ACTOR(inActor);

	// TODO: /* Call parent's virtual function */
	// TODO: parentClass=CLUTTER_ACTOR_CLASS(xfdashboard_actor_parent_class);
	// TODO: if(parentClass->leave_event)
	// TODO: {
		// TODO: parentClass->leave_event(inActor, inEvent);
	// TODO: }

	// TODO: /* Remove pseudo-class ":hover" because pointer left actor */
	// TODO: xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");

	// TODO: return(CLUTTER_EVENT_PROPAGATE);
// TODO: }

// TODO: /* Pointer entered actor */
// TODO: static gboolean _xfdashboard_actor_enter_event(ClutterActor *inActor, ClutterCrossingEvent *inEvent)
// TODO: {
	// TODO: XfdashboardActor		*self;
	// TODO: ClutterActorClass		*parentClass;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(inActor), CLUTTER_EVENT_PROPAGATE);

	// TODO: self=XFDASHBOARD_ACTOR(inActor);

	// TODO: /* Call parent's virtual function */
	// TODO: parentClass=CLUTTER_ACTOR_CLASS(xfdashboard_actor_parent_class);
	// TODO: if(parentClass->enter_event)
	// TODO: {
		// TODO: parentClass->enter_event(inActor, inEvent);
	// TODO: }

	// TODO: /* Add pseudo-class ":hover" because pointer entered actor */
	// TODO: xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");

	// TODO: return(CLUTTER_EVENT_PROPAGATE);
// TODO: }

// TODO: /* Actor was (re)parented */
// TODO: static void _xfdashboard_actor_parent_set(ClutterActor *inActor, ClutterActor *inOldParent)
// TODO: {
	// TODO: XfdashboardActor				*self;
	// TODO: XfdashboardActorPrivate			*priv;
	// TODO: ClutterActorClass				*parentClass;
	// TODO: ClutterActor					*parent;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));

	// TODO: self=XFDASHBOARD_ACTOR(inActor);
	// TODO: priv=self->priv;

	// TODO: /* Call parent's virtual function */
	// TODO: parentClass=CLUTTER_ACTOR_CLASS(xfdashboard_actor_parent_class);
	// TODO: if(parentClass->parent_set)
	// TODO: {
		// TODO: parentClass->parent_set(inActor, inOldParent);
	// TODO: }

	// TODO: /* Get new parent of actor */
	// TODO: parent=clutter_actor_get_parent(inActor);

	// TODO: /* Check if it is a newly created actor which is parented for the first time.
	 // TODO: * Then emit 'actor-created' signal on stage.
	 // TODO: */
	// TODO: if(priv->isFirstParent &&
		// TODO: !inOldParent &&
		// TODO: parent)
	// TODO: {
		// TODO: ClutterActor			*stage;

		// TODO: /* Get stage where this actor belongs to and emit signal at stage */
		// TODO: stage=clutter_actor_get_stage(inActor);
		// TODO: if(XFDASHBOARD_IS_STAGE(stage))
		// TODO: {
			// TODO: g_signal_emit_by_name(stage, "actor-created", inActor, NULL);
		// TODO: }

		// TODO: /* Set flag that a parent set and signal was emitted */
		// TODO: priv->isFirstParent=FALSE;
	// TODO: }

	// TODO: /* Invalide styling to get it recomputed because its ID (from point
	 // TODO: * of view of css) has changed. Also invalidate children as they might
	 // TODO: * reference the old, invalid parent or the new, valid one.
	 // TODO: */
	// TODO: _xfdashboard_actor_invalidate_recursive(CLUTTER_ACTOR(self));
// TODO: }

// TODO: /* Replace a running animation for old signal with the one for new signal */
// TODO: static XfdashboardAnimation* _xfdashboard_actor_replace_animation(XfdashboardActor *self,
																	// TODO: const gchar *inOldSignal,
																	// TODO: const gchar *inNewSignal)
// TODO: {
	// TODO: XfdashboardActorPrivate				*priv;
	// TODO: XfdashboardAnimation				*oldAnimation;
	// TODO: XfdashboardAnimation				*newAnimation;
	// TODO: GSList								*iter;
	// TODO: XfdashboardActorAnimationEntry		*data;

	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);
	// TODO: g_return_val_if_fail(inOldSignal && *inOldSignal, NULL);
	// TODO: g_return_val_if_fail(inNewSignal && *inNewSignal, NULL);

	// TODO: priv=self->priv;
	// TODO: oldAnimation=NULL;
	// TODO: newAnimation=NULL;

	// TODO: /* Iterate through list of animation and lookup animation for old signal */
	// TODO: for(iter=priv->animations; iter; iter=g_slist_next(iter))
	// TODO: {
		// TODO: /* Get animation entry at iterator */
		// TODO: data=(XfdashboardActorAnimationEntry*)iter->data;
		// TODO: if(!data) continue;

		// TODO: /* Check if animation entry matches the signal to lookup */
		// TODO: if(g_strcmp0(data->signal, inOldSignal)!=0) continue;

		// TODO: /* Found animation, so stop further iterations */
		// TODO: oldAnimation=data->animation;
	// TODO: }

	// TODO: /* Get animation for new signal to replace old one */
	// TODO: newAnimation=_xfdashboard_actor_add_animation(self, inNewSignal);

	// TODO: /* If an animation for old signal, stop it */
	// TODO: if(oldAnimation)
	// TODO: {
		// TODO: /* If no new animation will be started, ensure old one completes
		 // TODO: * before it will be removed.
		 // TODO: */
		// TODO: if(!newAnimation ||
			// TODO: !xfdashboard_animation_get_id(newAnimation))
		// TODO: {
			// TODO: xfdashboard_animation_ensure_complete(oldAnimation);
		// TODO: }

		// TODO: /* Stop old animation by unreffing object instance which calls the
		 // TODO: * done callback _xfdashboard_actor_animation_done() of animation.
		 // TODO: */
		// TODO: g_object_unref(oldAnimation);
	// TODO: }

	// TODO: /* Return new animation which replaced old one */
	// TODO: return(newAnimation);
// TODO: }

// TODO: /* Actor will be shown */
// TODO: static void _xfdashboard_actor_show(ClutterActor *inActor)
// TODO: {
	// TODO: XfdashboardActor			*self;
	// TODO: XfdashboardActorPrivate		*priv;
	// TODO: ClutterActorClass			*parentClass;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));

	// TODO: self=XFDASHBOARD_ACTOR(inActor);
	// TODO: priv=self->priv;

	// TODO: /* Set flag that actor requests to be shown */
	// TODO: priv->shouldVisible=TRUE;

	// TODO: /* Check if actor should be hidden forcibly */
	// TODO: if(!_xfdashboard_actor_can_be_visible(self)) return;

	// TODO: /* Call parent's virtual function */
	// TODO: parentClass=CLUTTER_ACTOR_CLASS(xfdashboard_actor_parent_class);
	// TODO: if(parentClass->show)
	// TODO: {
		// TODO: parentClass->show(inActor);
	// TODO: }

	// TODO: /* If actor is visible now check if pointer is inside this actor
	 // TODO: * then add pseudo-class ":hover" to it
	 // TODO: */
	// TODO: if(clutter_actor_has_pointer(inActor))
	// TODO: {
		// TODO: xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");
	// TODO: }

	// TODO: /* Stop any animation started for "hiding" actor which may be still running,
	 // TODO: * and lookup the one should be run when actor gets visible */
	// TODO: _xfdashboard_actor_replace_animation(self, "hide", "show");
// TODO: }

// TODO: /* Actor will be hidden */
// TODO: static void _xfdashboard_actor_hide_on_animation_done(XfdashboardActor *inActor, gpointer inUserData)
// TODO: {
	// TODO: ClutterActorClass		*parentClass;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));

	// TODO: /* Call parent's virtual function to hide actor */
	// TODO: parentClass=CLUTTER_ACTOR_CLASS(xfdashboard_actor_parent_class);
	// TODO: if(parentClass->hide)
	// TODO: {
		// TODO: parentClass->hide(CLUTTER_ACTOR(inActor));
	// TODO: }
// TODO: }

// TODO: static void _xfdashboard_actor_hide(ClutterActor *inActor)
// TODO: {
	// TODO: XfdashboardActor			*self;
	// TODO: XfdashboardActorPrivate		*priv;
	// TODO: XfdashboardAnimation		*animation;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(inActor));

	// TODO: self=XFDASHBOARD_ACTOR(inActor);
	// TODO: priv=self->priv;

	// TODO: /* Set flag that actor requests to be hidden */
	// TODO: priv->shouldVisible=FALSE;

	// TODO: /* Actor is hidden now so remove pseudo-class ":hover" because pointer cannot
	 // TODO: * be in an actor hidden.
	 // TODO: */
	// TODO: xfdashboard_stylable_remove_pseudo_class(XFDASHBOARD_STYLABLE(self), "hover");

	// TODO: /* Stop any animation started for "showing" actor which may be still running,
	 // TODO: * and lookup the one should be run when actor gets hidden.
	 // TODO: */
	// TODO: animation=_xfdashboard_actor_replace_animation(self, "show", "hide");
	// TODO: if(animation) g_signal_connect_swapped(animation, "animation-done", G_CALLBACK(_xfdashboard_actor_hide_on_animation_done), self);
		// TODO: else _xfdashboard_actor_hide_on_animation_done(self, NULL);
// TODO: }


/* IMPLEMENTATION: GObject */

/* Dispose this object */
static void _xfdashboard_actor_dispose(GObject *inObject)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;
	GtkWidget					*child;

	/* Set flag that actor will be destructed */
	// TODO: priv->inDestruction=TRUE;

	/* Release allocated variables */
	// TODO: if(priv->effects)
	// TODO: {
		// TODO: g_free(priv->effects);
		// TODO: priv->effects=NULL;
	// TODO: }

	// TODO: if(priv->animations)
	// TODO: {
		// TODO: /* Iterate through list of animation and call destruction function
		 // TODO: * _xfdashboard_actor_animation_entry_free() for each entry in list but
		 // TODO: * do not free the list itself with g_slist_free* function familiy as the
		 // TODO: * connected signal handler _xfdashboard_actor_animation_done() for
		 // TODO: * 'animation-done' will actually remove the this entry from list resulting
		 // TODO: * in an empty list with pointer NULL.
		 // TODO: */
		// TODO: g_slist_foreach(priv->animations, _xfdashboard_actor_animation_entry_free_dispose_callback, NULL);
		// TODO: priv->animations=NULL;
	// TODO: }

	// TODO: if(priv->allocationAnimation)
	// TODO: {
		// TODO: g_object_unref(priv->allocationAnimation);
		// TODO: priv->allocationAnimation=NULL;
	// TODO: }

	// TODO: if(priv->allocationInitialBox)
	// TODO: {
		// TODO: clutter_actor_box_free(priv->allocationInitialBox);
		// TODO: priv->allocationInitialBox=NULL;
	// TODO: }

	// TODO: if(priv->allocationTrackBox)
	// TODO: {
		// TODO: clutter_actor_box_free(priv->allocationTrackBox);
		// TODO: priv->allocationTrackBox=NULL;
	// TODO: }

	// TODO: priv->doAllocationAnimation=FALSE;

	/* Remove all children added to this actor */
	xfdashboard_actor_remove_all_children(self);

	/* Call parent's class dispose method */
	G_OBJECT_CLASS(xfdashboard_actor_parent_class)->dispose(inObject);
}

/* Set properties */
static void _xfdashboard_actor_set_property(GObject *inObject,
											guint inPropID,
											const GValue *inValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			xfdashboard_actor_set_request_mode(self, g_value_get_enum(inValue));
			break;

		case PROP_X_ALIGN:
			gtk_widget_set_halign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_Y_ALIGN:
			gtk_widget_set_valign(GTK_WIDGET(self), g_value_get_enum(inValue));
			break;

		case PROP_X_EXPAND:
			gtk_widget_set_hexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;

		case PROP_Y_EXPAND:
			gtk_widget_set_vexpand(GTK_WIDGET(self), g_value_get_boolean(inValue));
			break;


		// TODO: case PROP_CAN_FOCUS:
			// TODO: xfdashboard_actor_set_can_focus(self, g_value_get_boolean(inValue));
			// TODO: break;

		// TODO: case PROP_EFFECTS:
			// TODO: xfdashboard_actor_set_effects(self, g_value_get_string(inValue));
			// TODO: break;

		// TODO: case PROP_VISIBILITY:
			// TODO: xfdashboard_actor_set_visibility(self, g_value_get_boolean(inValue));
			// TODO: break;

		case PROP_STYLE_CLASSES:
			xfdashboard_stylable_set_classes(XFDASHBOARD_STYLABLE(self),
												g_value_get_string(inValue));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			xfdashboard_stylable_set_pseudo_classes(XFDASHBOARD_STYLABLE(self),
													g_value_get_string(inValue));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Get properties */
static void _xfdashboard_actor_get_property(GObject *inObject,
											guint inPropID,
											GValue *outValue,
											GParamSpec *inSpec)
{
	XfdashboardActor			*self=XFDASHBOARD_ACTOR(inObject);
	XfdashboardActorPrivate		*priv=self->priv;

	switch(inPropID)
	{
		case PROP_REQUEST_MODE:
			g_value_set_enum(outValue, priv->requestMode);
			break;

		case PROP_X_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_halign(GTK_WIDGET(self)));
			break;

		case PROP_Y_ALIGN:
			g_value_set_enum(outValue, gtk_widget_get_valign(GTK_WIDGET(self)));
			break;

		case PROP_X_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_hexpand(GTK_WIDGET(self)));
			break;

		case PROP_Y_EXPAND:
			g_value_set_boolean(outValue, gtk_widget_get_vexpand(GTK_WIDGET(self)));
			break;

		// TODO: case PROP_CAN_FOCUS:
			// TODO: g_value_set_boolean(outValue, priv->canFocus);
			// TODO: break;

		// TODO: case PROP_EFFECTS:
			// TODO: g_value_set_string(outValue, priv->effects);
			// TODO: break;

		// TODO: case PROP_VISIBILITY:
			// TODO: g_value_set_boolean(outValue, priv->visibility);
			// TODO: break;

		case PROP_STYLE_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_classes(XFDASHBOARD_STYLABLE(inObject)));
			break;

		case PROP_STYLE_PSEUDO_CLASSES:
			g_value_set_string(outValue, xfdashboard_stylable_get_pseudo_classes(XFDASHBOARD_STYLABLE(inObject)));
			break;

		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(inObject, inPropID, inSpec);
			break;
	}
}

/* Class initialization
 * Override functions in parent classes and define properties
 * and signals
 */
void xfdashboard_actor_class_init(XfdashboardActorClass *klass)
{
	GtkWidgetClass					*widgetClass=GTK_WIDGET_CLASS(klass);
	GObjectClass					*gobjectClass=G_OBJECT_CLASS(klass);
	XfdashboardStylableInterface	*stylableIface;

	/* Get interface class of XfdashboardStylable */
	stylableIface=g_type_default_interface_ref(XFDASHBOARD_TYPE_STYLABLE);

	/* Override functions */
	klass->get_preferred_width=_xfdashboard_actor_get_preferred_width;
	klass->get_preferred_height=_xfdashboard_actor_get_preferred_height;

	// TODO: widgetClass->parent_set=_xfdashboard_actor_parent_set;
	// TODO: widgetClass->enter_event=_xfdashboard_actor_enter_event;
	// TODO: widgetClass->leave_event=_xfdashboard_actor_leave_event;
	// TODO: widgetClass->show=_xfdashboard_actor_show;
	// TODO: widgetClass->hide=_xfdashboard_actor_hide;
	widgetClass->get_request_mode=_xfdashboard_actor_get_request_mode;
	widgetClass->measure=_xfdashboard_actor_measure;
	widgetClass->size_allocate=_xfdashboard_actor_size_allocate;

	gobjectClass->dispose=_xfdashboard_actor_dispose;
	gobjectClass->set_property=_xfdashboard_actor_set_property;
	gobjectClass->get_property=_xfdashboard_actor_get_property;

	/* Define properties */
	/**
	 * XfdashboardActor:request-mode:
	 *
	 * Request mode for the #XfdashboardActor. The request mode determines the
	 * type of geometry management used by the actor, either height for width
	 * (the default) or width for height.
	 */
	XfdashboardActorProperties[PROP_REQUEST_MODE]=
		g_param_spec_enum("request-mode",
							"Request Mode",
							"The actor’s request mode",
							GTK_TYPE_SIZE_REQUEST_MODE,
							GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH,
							G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

	/**
	 * XfdashboardActor:x-align:
	 *
	 * How to distribute horizontal space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:halign.
	 */
	XfdashboardActorProperties[PROP_X_ALIGN]=
		g_param_spec_override("x-align",
								g_object_class_find_property(gobjectClass, "halign"));

	/**
	 * XfdashboardActor:y-align:
	 *
	 * How to distribute vertical space if widget gets extra space, see
	 * #GtkAlign. This property is just an alias for #GtkWidget:valign.
	 */
	XfdashboardActorProperties[PROP_Y_ALIGN]=
		g_param_spec_override("y-align",
								g_object_class_find_property(gobjectClass, "valign"));

	/**
	 * XfdashboardActor:x-expand:
	 *
	 * Whether to expand horizontally. This property is just an alias for
	 * #GtkWidget:hexpand.
	 */
	XfdashboardActorProperties[PROP_X_EXPAND]=
		g_param_spec_override("x-expand",
								g_object_class_find_property(gobjectClass, "hexpand"));

	/**
	 * XfdashboardActor:y-expand:
	 *
	 * Whether to expand vertically. This property is just an alias for
	 * #GtkWidget:vexpand.
	 */
	XfdashboardActorProperties[PROP_Y_EXPAND]=
		g_param_spec_override("y-expand",
								g_object_class_find_property(gobjectClass, "vexpand"));

	// TODO: XfdashboardActorProperties[PROP_CAN_FOCUS]=
		// TODO: g_param_spec_boolean("can-focus",
								// TODO: "Can focus",
								// TODO: "A flag whether this actor can be focused",
								// TODO: FALSE,
								// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	// TODO: g_object_class_install_property(gobjectClass, PROP_CAN_FOCUS, XfdashboardActorProperties[PROP_CAN_FOCUS]);

	// TODO: XfdashboardActorProperties[PROP_EFFECTS]=
		// TODO: g_param_spec_string("effects",
								// TODO: "Effects",
								// TODO: "List of space-separated strings with IDs of effects set at this actor",
								// TODO: NULL,
								// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	// TODO: g_object_class_install_property(gobjectClass, PROP_EFFECTS, XfdashboardActorProperties[PROP_EFFECTS]);

	// TODO: XfdashboardActorProperties[PROP_VISIBILITY]=
		// TODO: g_param_spec_boolean("visibility",
								// TODO: "Visibility",
								// TODO: "This flag determines if this actor can be visible or should be forcibly hidden",
								// TODO: TRUE,
								// TODO: G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
	// TODO: g_object_class_install_property(gobjectClass, PROP_VISIBILITY, XfdashboardActorProperties[PROP_VISIBILITY]);

	/**
	 * XfdashboardActor:style-classes:
	 *
	 * A string containing the CSS classes set at this actor. If this actor has
	 * multiple classes set, each class is seperated with a dot. Only the first
	 * class is not prefixed by a dot.
	 */
	XfdashboardActorProperties[PROP_STYLE_CLASSES]=
		g_param_spec_override("style-classes",
								g_object_interface_find_property(stylableIface, "style-classes"));

	/**
	 * XfdashboardActor:style-pseudo-classes:
	 *
	 * A string containing the CSS pseudo classes set at this actor. If this
	 * actor has multiple pseudo classes set, each pseudo class is seperated
	 * with a colon. Only the first pseudo class is not prefixed by a colon.
	 */
	XfdashboardActorProperties[PROP_STYLE_PSEUDO_CLASSES]=
		g_param_spec_override("style-pseudo-classes",
								g_object_interface_find_property(stylableIface, "style-pseudo-classes"));

	g_object_class_install_properties(gobjectClass, PROP_LAST, XfdashboardActorProperties);

	/* Define stylable properties */
	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_ALIGN]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "halign");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_ALIGN]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "valign");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_X_EXPAND]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "hexpand");

	xfdashboard_stylable_install_property(gobjectClass, XfdashboardActorProperties[PROP_Y_EXPAND]);
	xfdashboard_stylable_install_property_by_name(gobjectClass, "vexpand");

	/* Release allocated resources */
	g_type_default_interface_unref(stylableIface);
}

/* Object initialization
 * Create private structure and set up default values
 */
void xfdashboard_actor_init(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	priv=self->priv=xfdashboard_actor_get_instance_private(self);

	/* Set up default values */
	priv->requestMode=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;

	// TODO: priv->inDestruction=FALSE;
	// TODO: priv->canFocus=FALSE;
	// TODO: priv->effects=NULL;
	// TODO: priv->lastThemeStyleSet=NULL;
	// TODO: priv->isFirstParent=TRUE;
	// TODO: priv->firstTimeMapped=FALSE;
	// TODO: priv->firstTimeMappedAnimation=NULL;
	// TODO: priv->animations=NULL;
	// TODO: priv->disallowAllocationAnimation=FALSE;
	// TODO: priv->doAllocationAnimation=FALSE;
	// TODO: priv->allocationAnimation=NULL;
	// TODO: priv->allocationInitialBox=NULL;
	// TODO: priv->allocationTrackBox=NULL;
	// TODO: priv->shouldVisible=TRUE;
	// TODO: priv->visibility=TRUE;

	/* Connect signals */
	// TODO: g_signal_connect(self, "notify::mapped", G_CALLBACK(_xfdashboard_actor_on_mapped_changed), NULL);
	// TODO: g_signal_connect(self, "allocation-changed", G_CALLBACK(_xfdashboard_actor_on_allocation_changed), NULL);
}


/* IMPLEMENTATION: Public API */

/**
 * xfdashboard_actor_new:
 *
 * Creates a new base actor widget.
 *
 * Returns: (transfer full) a newly #XfdashboardButton
 */
GtkWidget* xfdashboard_actor_new(void)
{
	return(GTK_WIDGET(g_object_new(XFDASHBOARD_TYPE_ACTOR, NULL)));
}

/**
 * xfdashboard_actor_get_stage:
 * @self: A #XfdashboardActor
 *
 * Determine the stage of type #XfdashboardStage the actor at @self belongs to.
 * If the stage cannot be determined, %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The #XfdashboardStage or %NULL
 */
XfdashboardStage* xfdashboard_actor_get_stage(XfdashboardActor *self)
{
	GtkWidget					*parent;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	/* Iterate through all parent widget and return the first one matching
	 * the type of a stage.
	 */
	parent=gtk_widget_get_parent(GTK_WIDGET(self));
	while(parent)
	{
		/* Check if currently iterated parent widget is a stage and return it
		 * if it matches.
		 */
		if(XFDASHBOARD_IS_STAGE(parent)) return(XFDASHBOARD_STAGE(parent));

		/* The currently iterated parent widget is not a stage, so check next
		 * parent widget.
		 */
		parent=gtk_widget_get_parent(parent);
	}

	/* If we get here, we did not find any stage, so return NULL */
	return(NULL);
}

/**
 * xfdashboard_actor_get_request_mode:
 * @widget: a `GtkWidget` instance
 *
 * Gets whether the widget prefers a height-for-width layout
 * or a width-for-height layout.
 *
 * Single-child widgets generally propagate the preference of
 * their child, more complex widgets need to request something
 * either in context of their children or in context of their
 * allocation capabilities.
 *
 * Returns: The `GtkSizeRequestMode` preferred by @widget.
 */

GtkSizeRequestMode xfdashboard_actor_get_request_mode(XfdashboardActor *self)
{
	XfdashboardActorPrivate		*priv;

	g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

	priv=self->priv;

	/* Return request mode of this actor */
	return(priv->requestMode);
}

/**
 * xfdashboard_actor_set_request_mode:
 * @self: A #XfdashboardActor
 * @inRequestMode: The #GtkSizeRequestMode with the request mode to set
 *
 * Sets the request mode to @inRequestMode at actor at @self which controls
 * if a height-for-width or a width-for-height layout is preferred.
 */
void xfdashboard_actor_set_request_mode(XfdashboardActor *self, GtkSizeRequestMode inRequestMode)
{
	XfdashboardActorPrivate		*priv;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inRequestMode>=GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH && inRequestMode<=GTK_SIZE_REQUEST_CONSTANT_SIZE);

	priv=self->priv;

	/* Set value if changed */
	if(priv->requestMode!=inRequestMode)
	{
		/* Set new value */
		priv->requestMode=inRequestMode;

		/* Force relayout of this actor */
		gtk_widget_queue_resize(GTK_WIDGET(self));
	}
}

/**
 * xfdashboard_actor_add_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 *
 * Adds @inChild to the children of actor at @self.
 */
void xfdashboard_actor_add_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Add child to end of list of children */
	gtk_widget_insert_before(inChild, GTK_WIDGET(self), NULL);
}

/**
 * xfdashboard_actor_remove_child:
 * @self: A #XfdashboardActor
 * @inChild: The child of type #GtkWidget to add
 *
 * Removes @inChild from actor at @self.
 *
 * It decreases the reference on the widget at @inChild and if it reaches zero,
 * the widget will be destroyed. If the widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_child(XfdashboardActor *self, GtkWidget *inChild)
{
	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(GTK_IS_WIDGET(inChild));

	/* Only remove the child if this actor is its parent */
	if(gtk_widget_get_parent(inChild)!=GTK_WIDGET(self)) return;

	/* Unparent the child as this actor is still its parent */
	gtk_widget_unparent(inChild);
}

/**
 * xfdashboard_actor_remove_all_children:
 * @self: A #XfdashboardActor
 *
 * Removes all children from actor at @self.
 *
 * It decreases the reference on each widget removed and if it any reaches zero,
 * that widget will be destroyed. If any widget should be kept, a reference must
 * be taken with g_object_ref() before calling this function to avoid its
 * destruction.
 */
void xfdashboard_actor_remove_all_children(XfdashboardActor *self)
{
	GtkWidget					*child;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	/* Unparent all children of this actor */
	while((child=gtk_widget_get_first_child(GTK_WIDGET(self))))
	{
		gtk_widget_unparent(child);
	}
}

/**
 * xfdashboard_actor_get_preferred_width:
 * @self: A #XfdashboardActor
 * @inForHeight: The height to determine the width for or -1 if size is unknown
 * @outMinWidth: (out) (optional): Location to store the minimum width
 * @outNaturalWidth: (out) (optional): Location to store the natural width
 * 
 * Determines the minimum and natural width of actor at @self for the requested
 * height at @inForHeight. If the height is unknown, -1 can be passed.
 *
 * The determined minimum width is stored at @outMinWidth and the natural width
 * is stored at @outNaturalWidth.
 */
void xfdashboard_actor_get_preferred_width(XfdashboardActor *self,
											gint inForHeight,
											gint *outMinWidth,
											gint *outNaturalWidth)
{
	XfdashboardActorClass		*klass;
	gint						minimum;
	gint						natural;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForHeight>=-1);

	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;

	/* Call virtual function to get minimum and natural sizes */
	if(klass->get_preferred_width)
	{
		klass->get_preferred_width(self, inForHeight, &minimum, &natural);
	}
		else
		{
			/* Warn as the virtual function was not overridden */
			XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, "get_preferred_width");
		}

	/* Set minimum and natural sizes */
	if(outMinWidth) *outMinWidth=minimum;
	if(outNaturalWidth) *outNaturalWidth=natural;
}

/**
 * xfdashboard_actor_get_preferred_height:
 * @self: A #XfdashboardActor
 * @inForWidth: The width to determine the width for or -1 if size is unknown
 * @outMinHeight: (out) (optional): Location to store the minimum height
 * @outNaturalHeight: (out) (optional): Location to store the natural height
 * 
 * Determines the minimum and natural height of actor at @self for the requested
 * width at @inForWidth. If the width is unknown, -1 can be passed.
 *
 * The determined minimum height is stored at @outMinHeight and the natural
 * height is stored at @outNaturalHeight.
 */
void xfdashboard_actor_get_preferred_height(XfdashboardActor *self,
											gint inForWidth,
											gint *outMinHeight,
											gint *outNaturalHeight)
{
	XfdashboardActorClass		*klass;
	gint						minimum;
	gint						natural;

	g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));
	g_return_if_fail(inForWidth>=-1);

	klass=XFDASHBOARD_ACTOR_GET_CLASS(self);
	minimum=0;
	natural=0;

	/* Call virtual function to get minimum and natural sizes */
	if(klass->get_preferred_height)
	{
		klass->get_preferred_height(self, inForWidth, &minimum, &natural);
	}
		else
		{
			/* Warn as the virtual function was not overridden */
			XFDASHBOARD_ACTOR_WARN_NOT_IMPLEMENTED(self, "get_preferred_height");
		}

	/* Set minimum and natural sizes */
	if(outMinHeight) *outMinHeight=minimum;
	if(outNaturalHeight) *outNaturalHeight=natural;
}

// TODO: /* Get/set "can-focus" flag of actor to indicate
 // TODO: * if this actor is focusable or not.
 // TODO: */
// TODO: gboolean xfdashboard_actor_get_can_focus(XfdashboardActor *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	// TODO: return(self->priv->canFocus);
// TODO: }

// TODO: void xfdashboard_actor_set_can_focus(XfdashboardActor *self, gboolean inCanFous)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->canFocus!=inCanFous)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->canFocus=inCanFous;

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_CAN_FOCUS]);
	// TODO: }
// TODO: }

// TODO: /* Get/set space-seperated list of IDs of effects used by this actor */
// TODO: const gchar* xfdashboard_actor_get_effects(XfdashboardActor *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), NULL);

	// TODO: return(self->priv->effects);
// TODO: }

// TODO: void xfdashboard_actor_set_effects(XfdashboardActor *self, const gchar *inEffects)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(g_strcmp0(priv->effects, inEffects)!=0)
	// TODO: {
		// TODO: /* Set value */
		// TODO: _xfdashboard_actor_update_effects(self, inEffects);

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_EFFECTS]);
	// TODO: }
// TODO: }

// TODO: /* Get/set "visibility" flag of actor to determine
 // TODO: * if this actor can be shown or should be hidden forcibly.
 // TODO: */
// TODO: gboolean xfdashboard_actor_get_visibility(XfdashboardActor *self)
// TODO: {
	// TODO: g_return_val_if_fail(XFDASHBOARD_IS_ACTOR(self), FALSE);

	// TODO: return(self->priv->visibility);
// TODO: }

// TODO: void xfdashboard_actor_set_visibility(XfdashboardActor *self, gboolean inVisibility)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;

	// TODO: /* Set value if changed */
	// TODO: if(priv->visibility!=inVisibility)
	// TODO: {
		// TODO: /* Set value */
		// TODO: priv->visibility=inVisibility;

		// TODO: /* Notify about property change */
		// TODO: g_object_notify_by_pspec(G_OBJECT(self), XfdashboardActorProperties[PROP_VISIBILITY]);

		// TODO: /* Update actors visibility */
		// TODO: if(!_xfdashboard_actor_can_be_visible(self))
		// TODO: {
			// TODO: clutter_actor_hide(CLUTTER_ACTOR(self));
		// TODO: }
			// TODO: else
			// TODO: {
				// TODO: clutter_actor_show(CLUTTER_ACTOR(self));
			// TODO: }
	// TODO: }
// TODO: }

// TODO: /* Requests to start an animation at next allocation change
 // TODO: * if theme defines an animation for move/resize.
 // TODO: */
// TODO: void xfdashboard_actor_enable_allocation_animation_once(XfdashboardActor *self)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;

	// TODO: /* Do nothing if this flag for requesting animation was already set */
	// TODO: if(priv->doAllocationAnimation) return;

	// TODO: /* Set flag to create and start animation at next allocation change */
	// TODO: priv->doAllocationAnimation=TRUE;

	// TODO: /* Use last tracked allocation as initial allocation box */
	// TODO: if(priv->allocationInitialBox)
	// TODO: {
		// TODO: clutter_actor_box_free(priv->allocationInitialBox);
		// TODO: priv->allocationInitialBox=NULL;
	// TODO: }

	// TODO: if(G_UNLIKELY(!priv->allocationTrackBox))
	// TODO: {
		// TODO: priv->allocationTrackBox=clutter_actor_box_new(0.0f, 0.0f, 0.0f, 0.0f);
	// TODO: }

	// TODO: priv->allocationInitialBox=clutter_actor_box_copy(priv->allocationTrackBox);
// TODO: }

// TODO: /* Calling clutter_actor_get_allocation_box() is dangerous with animationa
 // TODO: * because it may modify the internal state of the position and size of
 // TODO: * an actor used for initial values for position and size at the animation
 // TODO: * to run. Therefore this safe function exists which returns the last allocation
 // TODO: * set to this actor.
 // TODO: */
// TODO: void xfdashboard_actor_get_allocation_box(XfdashboardActor *self, ClutterActorBox *outAllocationBox)
// TODO: {
	// TODO: XfdashboardActorPrivate		*priv;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ACTOR(self));

	// TODO: priv=self->priv;

	// TODO: /* Get current allocation box from actor the unsafe way if tracked allocation box
	 // TODO: * must be initialized.
	 // TODO: */
	// TODO: if(G_UNLIKELY(!priv->allocationTrackBox))
	// TODO: {
		// TODO: priv->allocationTrackBox=clutter_actor_box_new(0.0f, 0.0f, 0.0f, 0.0f);
		// TODO: clutter_actor_get_allocation_box(CLUTTER_ACTOR(self), priv->allocationTrackBox);
	// TODO: }

	// TODO: /* Copy tracked allocation box to result */
	// TODO: if(G_LIKELY(outAllocationBox))
	// TODO: {
		// TODO: outAllocationBox->x1=priv->allocationTrackBox->x1;
		// TODO: outAllocationBox->x2=priv->allocationTrackBox->x2;
		// TODO: outAllocationBox->y1=priv->allocationTrackBox->y1;
		// TODO: outAllocationBox->y2=priv->allocationTrackBox->y2;
	// TODO: }
// TODO: }

// TODO: /* Destroys an actor but checks first if an animation should be played.
 // TODO: * If an animation for this actor exists, it will be played and after it
 // TODO: * has ended, it will be destroyed. If no animation exists, the actor will
 // TODO: * be destroyed immediately.
 // TODO: */
// TODO: static void _xfdashboard_actor_on_destroy_animation_done(XfdashboardAnimation *inAnimation,
															// TODO: gpointer inUserData)
// TODO: {
	// TODO: ClutterActor				*self;

	// TODO: g_return_if_fail(XFDASHBOARD_IS_ANIMATION(inAnimation));
	// TODO: g_return_if_fail(CLUTTER_IS_ACTOR(inUserData));

	// TODO: self=CLUTTER_ACTOR(inUserData);

	// TODO: /* Destroy animation has ended, so destroy actor now for real */
	// TODO: clutter_actor_destroy(self);
// TODO: }

// TODO: gboolean xfdashboard_actor_destroy(ClutterActor *self)
// TODO: {
	// TODO: XfdashboardAnimation		*animation;
	// TODO: gboolean					animationStarted;

	// TODO: g_return_val_if_fail(CLUTTER_IS_ACTOR(self), FALSE);

	// TODO: animation=NULL;
	// TODO: animationStarted=FALSE;

	// TODO: /* Check if an animation exists but only for actors derived from XfdashboardActor */
	// TODO: if(XFDASHBOARD_IS_ACTOR(self))
	// TODO: {
		// TODO: animation=xfdashboard_animation_new(XFDASHBOARD_ACTOR(self), "destroy", 0);
	// TODO: }

	// TODO: if(animation &&
		// TODO: !xfdashboard_animation_is_empty(animation))
	// TODO: {
		// TODO: /* Connect signal to destroy actor when animation has ended */
		// TODO: g_signal_connect_after(animation,
								// TODO: "animation-done",
								// TODO: G_CALLBACK(_xfdashboard_actor_on_destroy_animation_done),
								// TODO: self);

		// TODO: /* Set CSS pseudo-class that this actor is going to be destroyed */
		// TODO: xfdashboard_stylable_add_pseudo_class(XFDASHBOARD_STYLABLE(self), "destroying");

		// TODO: /* Start destroy animation and set flag that animation was
		 // TODO: * found and started.
		 // TODO: */
		// TODO: xfdashboard_animation_run(animation);
		// TODO: animationStarted=TRUE;

		// TODO: /* Take extra reference to keep animation alive as it will be
		 // TODO: * unreferenced when cleaning allocated resources.
		 // TODO: */
		// TODO: g_object_ref(animation);
	// TODO: }
		// TODO: else
		// TODO: {
			// TODO: /* No animation exists so destroy actor immediately */
			// TODO: clutter_actor_destroy(self);
		// TODO: }

	// TODO: /* Clean allocated resources */
	// TODO: if(animation) g_object_unref(animation);

	// TODO: /* Return TRUE if animation was found and started or FALSE if no
	 // TODO: * animation was found and actor as destroyed immediately.
	 // TODO: */
	// TODO: return(animationStarted);
// TODO: }

// TODO: void xfdashboard_actor_destroy_all_children(ClutterActor *self)
// TODO: {
	// TODO: ClutterActorIter		iter;

	// TODO: g_return_if_fail(CLUTTER_IS_ACTOR(self));

	// TODO: /* Iterate through children and destroy them */
	// TODO: g_object_freeze_notify(G_OBJECT(self));

	// TODO: clutter_actor_iter_init(&iter, self);
	// TODO: while(clutter_actor_iter_next(&iter, NULL))
	// TODO: {
		// TODO: xfdashboard_actor_iter_destroy(&iter);
	// TODO: }

	// TODO: g_object_thaw_notify(G_OBJECT(self));
// TODO: }

// TODO: gboolean xfdashboard_actor_iter_destroy(ClutterActorIter *self)
// TODO: {
	// TODO: /* Do not know currently how to wrap this safely, so just call
	 // TODO: * clutter_actor_iter_destroy() and return FALSE as no animation
	 // TODO: * was found (because we did not check ;) ).
	 // TODO: */
	// TODO: clutter_actor_iter_destroy(self);

	// TODO: /* Return TRUE if animation was found and started or FALSE if no
	 // TODO: * animation was found and actor as destroyed immediately.
	 // TODO: */
	// TODO: return(FALSE);
// TODO: }
